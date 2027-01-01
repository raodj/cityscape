#ifndef MODEL_VALIDATOR_CPP
#define MODEL_VALIDATOR_CPP

//---------------------------------------------------------------------------
//
// Copyright (c) PC2Lab Development Team
// All rights reserved.
//
// This file is part of free(dom) software -- you can redistribute it
// and/or modify it under the terms of the GNU General Public
// License (GPL)as published by the Free Software Foundation, either
// version 3 (GPL v3), or (at your option) a later version.
//
// The software is distributed in the hope that it will be useful, but
// WITHOUT ANY WARRANTY; without even the IMPLIED WARRANTY of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
//
// Miami University and PC2Lab makes no representations or warranties
// about the suitability of the software, either express or implied,
// including but not limited to the implied warranties of
// merchantability, fitness for a particular purpose, or
// non-infringement.  Miami University and PC2Lab is not be liable for
// any damages suffered by licensee as a result of using, result of
// using, modifying or distributing this software or its derivatives.
//
// By using or copying this Software, Licensee agrees to abide by the
// intellectual property laws, and all other applicable laws of the
// U.S., and the terms of this license.
//
// Authors: Dhananjai M. Rao       raodm@miamiOH.edu
//
//---------------------------------------------------------------------------

#include <numeric>
#include <climits>
#include <atomic>
#include "Utilities.h"
#include "ModelValidator.h"
#include "ShapeFile.h"
#include "OSMData.h"

int
ModelValidator::run(int argc, char *argv[]) {
    // Save the command-line args for future reference
    auto concat = [](const std::string& s1, const std::string& s2)
    { return s1 + " "  + s2; };
    actualCmdLineArgs = std::accumulate(argv, argv + argc, std::string(""),
                                        concat);
    int error = 0;  // Error from various helper methods.
    
    // First process the command-line args and ensure we have
    // necessary arguments for performing various operations.
    if ((error = processArgs(argc, argv)) != 0) {
        return error;  // Error processing command-line args.
    }

    // Load the model from the specified model file.
    OSMData model;
    if ((error = model.loadModel(cmdLineArgs.modelFilePath)) != 0) {
        std::cerr << "Error loading model from: " << cmdLineArgs.modelFilePath
                  << std::endl;
        return error;
    }

    ShapeFile censusTracts;
    if (!censusTracts.loadShapes(cmdLineArgs.censusShapeFile,
                                 cmdLineArgs.censusDbfFile)) {
        std::cerr << "Error loading census data from: "
                  << cmdLineArgs.censusShapeFile << " and "
                  << cmdLineArgs.censusDbfFile   << std::endl;
        return 1;
    }

    ShapeFile cityBounds;
    if (!cityBounds.loadShapes(cmdLineArgs.cityShapeFile,
                               cmdLineArgs.cityDbfFile)) {
        std::cerr << "Error loading census data from: "
                  << cmdLineArgs.cityShapeFile << " and "
                  << cmdLineArgs.cityDbfFile   << std::endl;
        return 2;
    }
    // Intersect the census tracts with city boundaries to retain just the
    // tracts that overlap with city bounds.
    std::cout << "include tracts count = " << cmdLineArgs.includeTracts.size() << std::endl;
    const ShapeFile cityCensusTracts =
        intersections(cityBounds, censusTracts, cmdLineArgs.includeTracts,
                      cmdLineArgs.excludeTracts);

    // Next load the population for each of the tracts from the census data
    // CSV file.
    const StrIntMap idPop = loadCensusData(cmdLineArgs.censusCSVfile);
    
    // Update the census tracts to draw populations
    ShapeFile cityTracts;
    double totalErr = 0;
    int totCensusPop = 0, totModelPop = 0;
    // In order to track unaccounted buildings or duplicate buildings
    // we use the map below. The key is buildingID and value is counts.
    BldVisitsMap bldVisits;
    for (const auto& [id, bld] : model.buildingMap) {
        bldVisits[id] = 0;
    }
    const std::vector<Ring>& cityCensusRings = cityCensusTracts.getRings();
#pragma omp parallel for reduction(+: totalErr, totCensusPop, totModelPop)
    for (size_t i = 0; i < cityCensusRings.size(); i++) {
        // Get the GeoID for this ring.
        const Ring srcRng = cityCensusRings.at(i);
        const std::string affgeoID = srcRng.getInfo("AFFGEOID");
        // Get the population for this ring from the census data.
        const int censusPop = idPop.at(affgeoID);
        const auto [modelPop, bldCount, homeCount, synBldCount]  =
            getModelPopulation(srcRng, model, bldVisits);
        double error  = 0;
        totCensusPop += censusPop;
        totModelPop  += modelPop;
        if (censusPop > modelPop) {
            // error  = std::abs(censusPop - modelPop) * 100.0 / censusPop;
            error  = (censusPop - modelPop) * 100.0 / censusPop;
        } else if (modelPop > censusPop) {
            // error  = std::abs(censusPop - modelPop) * 100.0 / modelPop;
            error  = (censusPop - modelPop) * 100.0 / modelPop;
        }
        // Create a new population ring for drawing.
        Ring rng(srcRng);
        rng.setKind(Ring::POPULATION_RING);
        rng.setPopulation(error);
        rng.addInfo(2, "census_pop", std::to_string(censusPop));
        rng.addInfo(2, "model_pop",  std::to_string(modelPop));
        rng.addInfo(2, "bld_count", std::to_string(bldCount));
        rng.addInfo(2, "homeCount", std::to_string(homeCount));        
        rng.addInfo(2, "synBldCount", std::to_string(synBldCount));
#pragma omp critical
        {
            cityTracts.addRing(rng);
            totalErr += std::abs(error);
            std::cout << affgeoID << ", " << censusPop << ",  " << modelPop
                      << ", " << error << ", " << bldCount << ", "
                      << homeCount << ", " << synBldCount << "\n";
        }
    }  // parallel-for
 
    const double avgTotErr = totalErr / cityCensusRings.size();
    std::cout << "Total error: " << totalErr << " from " 
              << cityCensusRings.size() << " tracts.\n";
    std::cout << "Total average error: " << avgTotErr << std::endl;
    std::cout << "Total cenus pop: " << totCensusPop << ", model pop: "
              << totModelPop << std::endl;
    cityTracts.addRings(cityBounds.getRings());

    // Add buildings that don't have visit count of 1
    int missedBldCount = 0, missedPopCount = 0, dblCountBld = 0;
    for (const auto& [id, count] : bldVisits) {
        if (count == 0) {
            // cityTracts.addRing(model.buildingMap.at(id).getShape());
            missedBldCount++;
            missedPopCount += model.buildingMap.at(id).population;
        } else if (count > 1) {
            dblCountBld++;
        }
    }
    std::cout << "Missed building count: " << missedBldCount
              << "\nMissed population  : " << missedPopCount
              << "\nDouble counted buildings: " << dblCountBld << std::endl;

    XFigHelper fig;
    if (!fig.setOutput(cmdLineArgs.xfigFilePath, false)) {
        std::cerr << "Error writing xfig file " << cmdLineArgs.xfigFilePath
                  << std::endl;
        return 4;
    }
    fig.generateColorTable({10, 10, 225}, {10, 225, 10}, {225, 10, 10});
    // Get the clip bounds to align the top-left corner at zero
    int xClip = -1, yClip = -1;
    cityTracts.genXFig(fig, xClip, yClip, cmdLineArgs.figScale, false,
                       {}, true, cmdLineArgs.xfigFilePath, 50, BLACK, false,
                       -100, 100, 10, false);
    
    // cityTracts.genXFig(cmdLineArgs.xfigFilePath, cmdLineArgs.figScale);
    return 0;  // All went well.
}

        
StrIntMap
ModelValidator::loadCensusData(const std::string& csvFilePath) const {
    StrIntMap idPop;
    std::ifstream csv(csvFilePath);
    if (!csv.good()) {
        throw std::runtime_error("Error opening " + csvFilePath);
    }
    // Read and check the header line to ensure column names are as expected
    std::string name, id, pop, dummy;
    std::getline(csv, name, ',');
    std::getline(csv, id, ',');
    std::getline(csv, pop, ',');
    std::getline(csv, dummy);  // Read rest of the header line
    if ((name != "NAME") || (id != "GEO_ID") || (pop != "P1_001N")) {
        throw std::runtime_error("The column names on 1st line are not "
                                 "as expected.");
    }
    // Process line by line of the data (we reuse variables)
    while (std::getline(csv, name, ',') && std::getline(csv, id, ',') &&
           std::getline(csv, pop, ',')  && std::getline(csv, dummy)) {
        idPop[id] = std::stoi(pop);
    }
    return idPop;
}

std::tuple<int, int, int, int>
ModelValidator::getModelPopulation(const Ring& ring, const OSMData& model,
                                   BldVisitsMap& bldVisits) const {
    int totPop = 0, bldCount = 0, synBldCount = 0, homeCount = 0;
    for (const auto& bldEntry : model.buildingMap) {
        const Building& bld = bldEntry.second;  // the building
        // if (ring.contains(bld.topLon, bld.topLat)) {
        const Point bldCenter = bld.getShape().getCentroid();
        if (ring.contains(bldCenter.first, bldCenter.second)) {
            totPop += bld.population;
            bldCount++;
            if (bld.isHome) {
                homeCount++;
            }
            if (bld.isSynthHome()) {
                synBldCount++;
            }
            bldVisits.at(bldEntry.first)++;
        }
    }
    return {totPop, bldCount, homeCount, synBldCount};
}

int
ModelValidator::getInfo(const Building& bld,
                        const std::string& infoKey) const {
    return bld.getInfo(infoKey);
}

void
ModelValidator::drawBuildings(const OSMData& model, XFigHelper& fig,
                             const std::string& infoKey,
                             int xClip, int yClip) {
    // In order to repurpose the features of drawing scale etc, we
    // just create a shape file object and add buildings to it as
    // rings.
    ShapeFile combined;   // holds both buildings + grids + population rings
    if (cmdLineArgs.drawBuildings) {
        for (const auto& bldEntry : model.buildingMap) {
            const Building& bld = bldEntry.second;  // Reference to building
            // Ignore buildings that are not in a specific ring, if set.
            /* if ((cmdLineArgs.drawPopRingID != -1) &&
                (bld.attributes != cmdLineArgs.drawPopRingID)) {
                continue;  // This building is not in the population ring.
                }*/
            // Create a ring for this building if the info is non-zero
            // Get info to use as population for the building
            int info = bld.getInfo(infoKey);
            // To keep the average income figure clearly visible, we truncate
            // everything below 10k to 0.
            info = ((infoKey == "avg_income" && (info < 10'000)) ? 0 : info);
            // if (bld.isHome && info > 0) {
            combined.addRing(getBldRing(bldEntry.first, bld, infoKey));
            //}
        }
    }

    if (cmdLineArgs.drawWays) {
        for (const auto& wayEntry : model.wayMap) {
            const Way& way = wayEntry.second;
            /*if ((cmdLineArgs.drawPopRingID != -1) &&
                !isInRing(model, model.popRings.at(cmdLineArgs.drawPopRingID),
                          way)) {
                // This way is not in the ring of interest.
                continue;
                }*/
            combined.addRing(getWayRing(model, way));
        }
    }
    
    // Draw communities if requested
    /*
    if (cmdLineArgs.drawCommunities) {
        for (size_t i = 0; i < cmdLineArgs.shapeFilePaths.size(); i++) {
            ShapeFile shpFile;
            if (shpFile.loadShapes(cmdLineArgs.shapeFilePaths[i],
                                   cmdLineArgs.dbfFilePaths[i])) {
                combined.addRings(shpFile.getRings());
            }
        }
    }
    */
    
    // Draw population rings if requested 
    if (cmdLineArgs.drawPopulations) {
        for (const Ring& pr : model.popRings) {
            Ring ring = pr;
            std::string idLabel = std::to_string(pr.getRingID());

            // Add the ring geometry to the combined shape
            combined.addRing(ring);

            // Drawing ID text explicitly at ring centroid
            Point center = ring.getCentroid();
            int xfigX, xfigY;
            getXYValues(center.second, center.first, xfigX, xfigY,
                        cmdLineArgs.figScale * XFIG_SCALE, false);
            xfigX -= xClip;
            xfigY -= yClip;
            fig.drawText(idLabel, xfigX, xfigY, CENTER_JUSTIFIED, 4, 10, 0, 28);
        }
    }

    //  Generate XFig with everything 
    combined.genXFig(fig, xClip, yClip, cmdLineArgs.figScale,
                     false, {}, true, cmdLineArgs.modelFilePath,
                     50, -1);
}


bool
ModelValidator::isInRing(const OSMData& model, const Ring& popRing,
                        const Way& way) const {
    for (const long nodeID : way.nodeList) {
        // Get the node entry corresponding to the nodeID
        const Node node = model.nodeList.at(nodeID);
        if (popRing.contains(node.longitude, node.latitude) ||
            popRing.isNear(node.longitude, node.latitude)) {
            return true;
        }
    }
    return false;
}

Ring
ModelValidator::getBldRing(int bldId, const Building& bld,
                          const std::string& infoKey) const {
    // Get info to use as population for the building
    const int info = bld.getInfo(infoKey);
    // Create the top-left and bottom-right points.
    const Point topLeft(bld.topLon, bld.topLat),
        botRight(bld.botLon, bld.botLat);
    const std::string entInfo = "bldId: " + std::to_string(bld.id) +
        "--" + infoKey + ": " + std::to_string(info) +
        ", isHome: " + (bld.isHome ? "true" : "false") +
        ", kind: " + bld.kind;
    const std::vector<Ring::Info> infoList = {{0, "info",  entInfo }};
    // Create a ring for this building.
    Ring bldRng(topLeft, botRight, info, bldId, bldId, infoList);
    bldRng.setKind(bld.isSynthHome() ? Ring::SYNTH_BUILDING_RING :
                   Ring::BUILDING_RING);
    return bldRng;
}

std::string
ModelValidator::getColumn(const std::string& line, const int column,
                      const char delim) {
    int currCol = 0, startPos = 0;
    while (currCol < column) {
        startPos = line.find(delim, startPos + 1) + 1;
        currCol++;
    }
    int nextTab = line.find(delim, startPos + 1);
    return line.substr(startPos, nextTab - startPos);
}


Ring
ModelValidator::getWayRing(const OSMData& model, const Way& way) const {
    // Create the list of latitudes and longitudes for each node.
    std::vector<double> latList, lonList;
    for (const long nodeID : way.nodeList) {
        const Node& node = model.nodeList.at(nodeID);
        latList.push_back(node.latitude);
        lonList.push_back(node.longitude);
    }
    // Create and return ring.
    return Ring(way.id, -1, Ring::ARC_RING, latList.size(), &lonList[0],
                &latList[0], way.getInfo());
}

int
ModelValidator::processArgs(int argc, char *argv[]) {
    // Make the arg_record to process command-line arguments.
    ArgParser::ArgRecord arg_list[] = {
        {"--census-shp", "Census shape files to be used",
         &cmdLineArgs.censusShapeFile, ArgParser::STRING },
        {"--census-dbf", "Census DBF file to be used",
         &cmdLineArgs.censusDbfFile, ArgParser::STRING },
        {"--city-shp", "City shape files to be used",
         &cmdLineArgs.cityShapeFile, ArgParser::STRING },
        {"--city-dbf", "City DBF file to be used",
         &cmdLineArgs.cityDbfFile, ArgParser::STRING },
        {"--census-csv", "Census CSV file for reference population per tract",
         &cmdLineArgs.censusCSVfile, ArgParser::STRING },
        {"--xfig", "The output XFig file",
         &cmdLineArgs.xfigFilePath, ArgParser::STRING},
        {"--scale", "The size of the output map",
         &cmdLineArgs.figScale, ArgParser::INTEGER},
        {"--label-cols", "Shapes metadata columns to use for labels",
         &cmdLineArgs.labelColNames, ArgParser::STRING_LIST},
        {"--model", "The model text file to be validated",
         &cmdLineArgs.modelFilePath, ArgParser::STRING},
        {"--draw-buildings", "Draw building rings from the model",
         &cmdLineArgs.drawBuildings, ArgParser::BOOLEAN},
        {"--draw-ways", "Draw roadways in the model",
         &cmdLineArgs.drawWays, ArgParser::BOOLEAN},
        {"--tract-lap-perc", "Tract to community shape overlap percentage [0-1]",
         &cmdLineArgs.tractOverlapPerc, ArgParser::DOUBLE},
        {"--include-tracts", "Tract GEOIDs that must be included",
         &cmdLineArgs.includeTracts, ArgParser::STRING_LIST},
        {"--exclude-tracts", "Tract GEOIDs that must be exclude",
         &cmdLineArgs.excludeTracts, ArgParser::STRING_LIST},
        {"", "", NULL, ArgParser::INVALID}
    };
    // Process the command-line arguments.
    ArgParser ap(arg_list);
    ap.parseArguments(argc, argv, true);

    // Ensure that necessary input files are specifed.
    if (!checkArg("--census-shp", cmdLineArgs.censusShapeFile)  ||
        !checkArg("--census-dbf", cmdLineArgs.censusDbfFile)    ||
        !checkArg("--city-shp",   cmdLineArgs.cityShapeFile)    ||
        !checkArg("--city-dbf",   cmdLineArgs.cityDbfFile)      ||
        !checkArg("--model",      cmdLineArgs.modelFilePath)    ||
        !checkArg("--census-csv", cmdLineArgs.censusCSVfile)) {
        return 2; // invalid arg(s)
    }

    // Things seem fine so far
    return 0;
}

bool
ModelValidator:: checkArg(const std::string& cmdLineArg,
                          const std::string& cmdLineVal,
                          const bool chkFile) const {
    if (cmdLineVal.empty()) {
        std::cerr << "A value was not specified for " << cmdLineArg
                  << ". Use --help for full list of arguments.\n";
        return false;  // invalid arg
    }
    if (chkFile) {
        std::ifstream tmpFile(cmdLineVal);
        if (!tmpFile.good()) {
            std::cerr << "Unable to open " << cmdLineVal << "for reading.\n";
            return false;  // input file isn't readable
        }
    }
    return true;  // Looks ok.
}

ShapeFile
ModelValidator::intersections(const ShapeFile& primary,
                              const ShapeFile& secondary,
                              const StringList& includeList,
                              const StringList& excludeList) const {
    // The resulting shapefile with shapes from secondary that
    // intersect with the primary.
    ShapeFile intersection;
    std::unordered_map<int, bool> dupeRing;
#pragma omp parallel for schedule(guided)
    for (int secIdx = 0; (secIdx < secondary.getRingCount()); secIdx++) {
        // Get the ring that we are working with
        const Ring& secRing = secondary.getRing(secIdx);
        // Check intersection between secondary ring with all primary rings.
        for (int priIdx = 0; (priIdx < primary.getRingCount()); priIdx++) {
            const Ring& priRing = primary.getRing(priIdx);
            if (secRing.intersects(priRing)) {
                // Found an intersection. However, some intersections
                // at the edge can cause false positive matches.
                const Ring interRing = secRing.intersection(priRing);
                bool isCenterInPriRing = false;
                // For tiny intersections calculating centroid can fail
                if (interRing.getArea() > 0.0001) {
                    const Point interCentroid = interRing.getCentroid();
                    isCenterInPriRing = priRing.contains(interCentroid.second,
                                                         interCentroid.first);
                }
                const std::string geoId = secRing.getInfo("GEOID");
                const bool mustInclude = isInList(includeList, geoId);
                const bool mustExclude = isInList(excludeList, geoId);
                if (!mustExclude &&
                    (mustInclude ||
                     (interRing.getArea() / secRing.getArea() > 0.1))) {
                    // Found a match.
#pragma omp critical (intersect)
                    {  // critical section 
                        if (dupeRing.find(secIdx) == dupeRing.end()) {
                            Ring rngCopy(secRing);
                            rngCopy.addInfo(2, "inter_area", std::to_string(interRing.getArea()));
                            rngCopy.addInfo(2, "shp_area", std::to_string(secRing.getArea()));                            
                            rngCopy.addInfo(3, "center_inside", std::to_string(isCenterInPriRing));
                            intersection.addRing(rngCopy);
                            dupeRing[secIdx] = true;
                        }
                    }  // critical section
                }
            }
        }
    }  // omp parallel

    // Return intersecting shapes back.
    return intersection;
}

int main(int argc, char *argv[]) {
    ModelValidator validator;
    return validator.run(argc, argv);
}

#endif
