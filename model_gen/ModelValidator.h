#ifndef MODEL_VALIDATOR_H
#define MODEL_VALIDATOR_H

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

#include <unordered_map>
#include <set>
#include <atomic>
#include "XFigHelper.h"
#include "ArgParser.h"
#include "ShapeFile.h"
#include "OSMData.h"

/** A shortcut to a pair that holds the key and value */
using KeyValue = std::pair<std::string, std::string>;

/** An alias to streamline code below */
using StringList = ArgParser::StringList;

/** Synonym to streamline reference to an unordered_map */
using StrIntMap = std::unordered_map<std::string, int>;

/** In order to track unaccounted buildings or duplicate buildings
 * we use the map below. The key is buildingID and value is counts.
 */
using BldVisitsMap = std::unordered_map<long, std::atomic<int>>;

/**
 * This top-level class was added to compare the population in a given
 * census tract with population in a model.
 */
class ModelValidator {
public:
    /** The top-level method that coordinates the various tasks.
        
        This method essentially calls various internal helper methods
        in the following order:

        <ol>

        <li>First it calls loadShapeFile method which loads the
        specified census tract and city boundary shape files. It
        intersects the two to retain just the census tract shapes that
        overlap with the city bounds.</li>

        <li>Next it loads the specified model using an OSMData object.
        This model contains information about the buildings and the
        households in the buildings.</li>

        <li>Then the program computes the number of people in the
        model associated with each census tract.<li>

        <li>The expected (from census) and observed (in the model)
        populations in each census tract is printed for analysis.</li>

        </ol>
    */
    int run(int argc, char *argv[]);
    
protected:
    /** Internal helper method to parse command-line arguments and
        poulate the internal cmdLineArgs object with pertinent
        information.

        This method internally uses the ArgParser to parse out the
        command-line argument specified by the user.

        \param[in] args The number of command-line arguments -- i.e.,
        the size of the argv array.

        \param[in] argv The actual command-line arguments.

        \return This method returns zero if the command-line arguments
        were successfully processed.  On errors it returns a non-zero
        error code.
    */
    int processArgs(int argc, char *argv[]);

    /**
       Helper method to get a specific column from a given string
       based on a given delimiter.

       \param[in] line The line from where a given column is to be
       extracted.

       \param[in] column The zero-based index of the column to be
       returned.

       \param[in] delim An optional delimiter character. The default
       is a tab.
    */
    std::string getColumn(const std::string& line, const int column,
                          const char delim = '\t');

protected:
    /** Helper method to return intersecting shapes between a primary
        and secondary set of shapes.  This helper method is used to
        intersect the census tracts with city boundaries to retain
        just the relevant census tract for further analysis.

        \param[in] primary The primary shape file to be used for
        intersections. E.g. city boundaries or typically larger shapes.

        \param[in] secondary The secondary shape file to be used for
        intersections. E.g. census tracts or typically smaller shapes.

        \param[in] includeList The list of secondary shape file to be
        included.

        \param[in] excludeList The list of secondary shapes that
        should not be included.
    */
    ShapeFile intersections(const ShapeFile& primary,
                            const ShapeFile& secondary,
                            const StringList& includeList = {},
                            const StringList& excludeList = {}) const;

    int getInfo(const Building& bld, const std::string& infoKey) const;
    
    void drawBuildings(const OSMData& model, XFigHelper& fig,
                       const std::string& infoKey, int xClip, int yClip);

    Ring getBldRing(int bldId, const Building& bld,
                    const std::string& infoKey) const;

    bool isInList(const StringList& list, const std::string& val) const {
        return std::find(list.begin(), list.end(), val) != list.end();
    }
    
protected:
    /** Helper method to generate an arc-ring for a given way to ease
        plotting


        \param[in] way The way whose nodes are to be convereted to a Ring

        \return A ring containing teh nodes of the Way.
    */
    Ring getWayRing(const OSMData& model, const Way& way) const;

    /** Internal helper method to determine if a given way intersects
        with the give population ring.

        \param[in] popRing The population ring through which the way
        is expected to run.

        \param[in] way The roadway to be checked if it intersects with
        the given popRing.
     */
    bool isInRing(const OSMData& model, const Ring& popRing,
                  const Way& way) const;

    /**
       Checks a given string command-line argument to ensure it is
       valid and not empty.

       \param[in] cmdLineArg The command-line argument
       (e.g. "--model") being validated.

       \param[in] cmdLineVal The command-line argument (value) to be
       validated.

       \param[in] chkFile Checks to ensure the cmdLineArg is readable.

       \return Returns true if the value is correct and file is readable.
    */
    bool checkArg(const std::string& cmdLineArg, const std::string& cmdLineVal,
                  const bool chkFile = true) const;

    /**
       Helper method to load the GEO_ID (2nd column) and P1_001N (total
       population from 3rd column) from a given census CSV download
       file. This CSV can be downloaded from the US census bureau via
       --
       <code>
       curl -g -o illinois_tract_pop_2020.csv "https://api.census.gov/data/2020/dec/dhc?get=NAME,GEO_ID,P1_001N&for=tract:*&in=state:${FIPS_CODE}&outputFormat=csv&key=${CENSUS_API_KEY}"
       </code>

       \param[in] csvFilePath The file path from where the CSV data is
       to be loaded.

       \return An map with GEO_ID as the key and the total population
       as the value for each GEO_ID.
    */
    StrIntMap loadCensusData(const std::string& csvFilePath) const;

    /**
       Helper method to get the total population for a given
       ring. This method iterates over all the bulidings to find
       buildings with a given ring. Note that the centroid of a
       building is used to determine if a building is present in a
       ring (that way a building is not double-counted in multiple
       rings).

       \param[in] ring The ring for which the population from the
       model is to be returned.

       \return The total number of people for all the buildings whose
       centroid lies within the ring.
    */
    std::tuple<int, int, int, int>
    getModelPopulation(const Ring& ring, const OSMData& model,
                       BldVisitsMap& bldVisits) const;
    
private:
    /** This is a simple inner class that is used to conveniently
        encapsulate various command-line arguments that is used by the
        model generator.  This encapsulation streamlines managing
        several different command-line arguments in a streamlined
        manner
    */
    class CmdLineArgs {
    public:
        /** The path to the census shape files from where census
            shapes are to be loaded. */
        std::string censusShapeFile;

        /** The path to the corresponding census DBF file */
        std::string censusDbfFile;

        /** The path to the city boundary shape file. */
        std::string cityShapeFile;

        /** The path to the corresponding city bounddary DBF file */
        std::string cityDbfFile;

        /** The path to the census CSV file from where population for
            each census tract is to be obtained.  This file must be
            the one downloaded via the following command --

            <code>
            curl -g -o illinois_tract_pop_2020.csv "https://api.census.gov/data/2020/dec/dhc?get=NAME,GEO_ID,P1_001N&for=tract:*&in=state:${FIPS_CODE}&outputFormat=csv&key=${CENSUS_API_KEY}"            
            </code>
        */
        std::string censusCSVfile;
        
        /** A list of column names in the shapes files that are to be
            included in the XFIG file to ease visual cross
            referencing.
        */
        ArgParser::StringList labelColNames = {"area_numbe", "community"};
        
        /**
           The starting level in XFig for shapes. Each shape skips 10
           levels to ease isolating them in XFig for visualization.
        */
        int startShapeLevel = 100;
        
        /** Path to the output XFIG figure file to which the model is
            to be written for visualization and validation */
        std::string xfigFilePath;
        
        /** The scale for the output XFIG figure so that various
            shapes and information are readable
        */
        int figScale = 16384000;
        
        /** Flag to indicate if building rings from the model are to
            be drawn.  This flag is enabled by the --draw-buildings
            command-line option.
        */
        bool drawBuildings = false;

        /** Flag to indicate if population rings from the model are to
            be drawn.  This flag is enabled by the --draw-populations
            command-line option.
        */
        bool drawPopulations = false;

        /** The path to the model text file from where building data
            is to be obtained.
         */
        std::string modelFilePath;

        /** Draw roadways in the model */
        bool drawWays = false;

        /** Census to community overlap percentage to use to include tract */
        bool tractOverlapPerc = 0.3;

        /** Census tracts to include. This is useful when small
            islands (like in NYC) are mapped to one large tract and
            hence the overlap percentage is too small */
        ArgParser::StringList includeTracts;

        /** Census tracts to exclude. This is useful in case some
            tracts at edges of boundaries get accidentally
            included. */
        ArgParser::StringList excludeTracts;
    } cmdLineArgs;

    /** This is just a copy of the command-line arguments supplied to
        the run method.  This vector is used to write the command-line
        arguments used to generate a model to a given model file.
    */
    std::string actualCmdLineArgs;
};

#endif
