#---------------------------------------------------------------------------
#
# Copyright (c) PC2Lab Development Team
# All rights reserved.
#
# This file is part of free(dom) software -- you can redistribute it
# and/or modify it under the terms of the GNU General Public
# License (GPL)as published by the Free Software Foundation, either
# version 3 (GPL v3), or (at your option) a later version.
#
# The software is distributed in the hope that it will be useful, but
# WITHOUT ANY WARRANTY; without even the IMPLIED WARRANTY of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
#
# Miami University and PC2Lab makes no representations or warranties
# about the suitability of the software, either express or implied,
# including but not limited to the implied warranties of
# merchantability, fitness for a particular purpose, or
# non-infringement.  Miami University and PC2Lab is not be liable for
# any damages suffered by licensee as a result of using, result of
# using, modifying or distributing this software or its derivatives.
#
# By using or copying this Software, Licensee agrees to abide by the
# intellectual property laws, and all other applicable laws of the
# U.S., and the terms of this license.
#
# Authors: Dhananjai M. Rao       raodm@miamiOH.edu
#
#---------------------------------------------------------------------------

bin_PROGRAMS = modelgen pathfinder drawshapes riskanalyzer accidents_collator draw_buildings schedule_generator model_validator

AM_CXXFLAGS = -g -Wall -std=c++17 -DDEVELOPER_ASSERTIONS -fopenmp

modelgen_LDADD =
modelgen_DEPENDENCIES=

if GDAL
AM_CXXFLAGS += -I$(GDAL)/include -DHAVE_GDAL  -I /usr/include/gdal
modelgen_LDFLAGS = -L$(GDAL)/lib
modelgen_LDADD += -lgdal
endif

modelgen_SOURCES = \
	shapefil.h \
	shpopen.c \
	shptree.c \
	dbfopen.c \
	ArgParser.cpp \
	ArgParser.h \
	Ring.cpp \
	Ring.h \
	ShapeFile.cpp \
	ShapeFile.h \
	Utilities.cpp \
	Utilities.h \
	XFigHelper.cpp \
	XFigHelper.h \
	PopulationRingGenerator.h \
	PopulationRingGenerator.cpp \
	Options.h \
	Options.cpp \
	ModelGenerator.h \
	ModelGenerator.cpp \
	Building.h \
	Building.cpp \
	Node.h \
	Node.cpp \
	Way.h \
	Way.cpp \
	main.cpp \
	PUMS.h \
	PUMS.cpp \
	PUMSHousehold.h \
	PUMSHousehold.cpp \
	PUMSPerson.h \
	PUMSPerson.cpp \
	ScheduleEntry.h \
	ScheduleEntry.cpp

pathfinder_SOURCES = \
	shapefil.h \
	shpopen.c \
	shptree.c \
	dbfopen.c \
	ArgParser.cpp \
	ArgParser.h \
	Utilities.cpp \
	Utilities.h \
	XFigHelper.cpp \
	XFigHelper.h \
	Ring.h \
	Ring.cpp \
	Building.h \
	PUMSHousehold.h \
	PUMSHousehold.cpp \
	PUMSPerson.h \
	PUMSPerson.cpp \
	Building.cpp \
	Node.h \
	Node.cpp \
	Way.h \
	Way.cpp \
	PopRing.h \
	PopRing.cpp \
	PathSegment.h \
	PathSegment.cpp \
	PathFinder.h \
	PathFinder.cpp \
	IndexedPriorityQueue.h \
	ShapeFile.h \
	ShapeFile.cpp \
	OSMData.h \
	OSMData.cpp \
	PathFinderTester.h \
	PathFinderTester.cpp \
	ShpBldCatalog.h \
	ShpBldCatalog.cpp \
	ScheduleEntry.h \
	ScheduleEntry.cpp

pathfinder_LDADD =

if GDAL
pathfinder_LDFLAGS = -L$(GDAL)/lib
pathfinder_LDADD += -lgdal
endif

drawshapes_SOURCES = \
	shapefil.h \
	shpopen.c \
	shptree.c \
	dbfopen.c \
	ArgParser.cpp \
	ArgParser.h \
	Utilities.cpp \
	Utilities.h \
	XFigHelper.cpp \
	XFigHelper.h \
	Ring.h \
	Ring.cpp \
	PopRing.h \
	PopRing.cpp \
	ShapeFile.h \
	ShapeFile.cpp \
	DrawShapes.h\
	DrawShapes.cpp

drawshapes_LDADD =

if GDAL
drawshapes_LDFLAGS = -L$(GDAL)/lib
drawshapes_LDADD += -lgdal
endif

riskanalyzer_SOURCES = \
	shapefil.h \
	shpopen.c \
	shptree.c \
	dbfopen.c \
	ArgParser.cpp \
	ArgParser.h \
	Utilities.cpp \
	Utilities.h \
	XFigHelper.cpp \
	XFigHelper.h \
	Ring.h \
	Ring.cpp \
	Building.h \
	Building.cpp \
	PUMSHousehold.h \
	PUMSHousehold.cpp \
	PUMSPerson.h \
	PUMSPerson.cpp \
	Node.h \
	Node.cpp \
	Way.h \
	Way.cpp \
	PopRing.h \
	PopRing.cpp \
	PathSegment.h \
	PathSegment.cpp \
	PathFinder.h \
	PathFinder.cpp \
	IndexedPriorityQueue.h \
	ShapeFile.h \
	ShapeFile.cpp \
	OSMData.h \
	OSMData.cpp \
	ShpBldCatalog.h \
	ShpBldCatalog.cpp \
	WayRiskAnalyzer.h \
	WayRiskAnalyzer.cpp \
	Stopwatch.h \
	Stopwatch.cpp \
	ScheduleEntry.h \
	ScheduleEntry.cpp

riskanalyzer_LDADD =
if GDAL
riskanalyzer_LDFLAGS = -L$(GDAL)/lib
riskanalyzer_LDADD  += -lgdal
endif

accidents_collator_SOURCES = \
	ArgParser.cpp \
	ArgParser.h \
	Utilities.cpp \
	Utilities.h \
	XFigHelper.cpp \
	XFigHelper.h \
	Ring.h \
	Ring.cpp \
	Building.h \
	Building.cpp \
	PUMSHousehold.h \
	PUMSHousehold.cpp \
	PUMSPerson.h \
	PUMSPerson.cpp \
	Node.h \
	Node.cpp \
	Way.h \
	Way.cpp \
	PopRing.h \
	PopRing.cpp \
	PathSegment.h \
	PathSegment.cpp \
	PathFinder.h \
	OSMData.h \
	OSMData.cpp \
	ShapeFile.h \
	ShapeFile.cpp \
	AccidentsCollator.h \
	AccidentsCollator.cpp \
	ScheduleEntry.h \
	ScheduleEntry.cpp

accidents_collator_LDADD =
if GDAL
accidents_collator_LDFLAGS = -L$(GDAL)/lib
accidents_collator_LDADD  += -lgdal
endif

draw_buildings_SOURCES = \
	shapefil.h \
	shpopen.c \
	shptree.c \
	dbfopen.c \
	ArgParser.cpp \
	ArgParser.h \
	Utilities.cpp \
	Utilities.h \
	XFigHelper.cpp \
	XFigHelper.h \
	Ring.h \
	Ring.cpp \
	PopRing.h \
	PopRing.cpp \
	ShapeFile.h \
	ShapeFile.cpp \
	Building.h \
	Building.cpp \
	PUMSHousehold.h \
	PUMSHousehold.cpp \
	PUMSPerson.h \
	PUMSPerson.cpp \
	Node.h \
	Node.cpp \
	Way.h \
	Way.cpp \
	OSMData.h \
	OSMData.cpp \
	DrawBuildings.h\
	DrawBuildings.cpp \
	ScheduleEntry.h \
	ScheduleEntry.cpp

draw_buildings_LDADD =

if GDAL
draw_buildings_LDFLAGS = -L$(GDAL)/lib
draw_buildings_LDADD += -lgdal
endif

schedule_generator_SOURCES = \
	shapefil.h \
	shpopen.c \
	shptree.c \
	dbfopen.c \
	ArgParser.cpp \
	ArgParser.h \
	Utilities.cpp \
	Utilities.h \
	XFigHelper.cpp \
	XFigHelper.h \
	Ring.h \
	Ring.cpp \
	PopRing.h \
	PopRing.cpp \
	ShapeFile.h \
	ShapeFile.cpp \
	Building.h \
	Building.cpp \
	PUMSHousehold.h \
	PUMSHousehold.cpp \
	PUMSPerson.h \
	PUMSPerson.cpp \
	Node.h \
	Node.cpp \
	Way.h \
	Way.cpp \
	OSMData.h \
	OSMData.cpp \
	ScheduleGenerator.h \
	ScheduleGenerator.cpp \
	PathFinder.h \
	PathFinder.cpp \
	PathSegment.h \
	PathSegment.cpp \
	WorkBuildingSelector.h \
	WorkBuildingSelector.cpp \
	Stopwatch.h \
	Stopwatch.cpp \
	RadiusFilterWorkBuildingAssigner.h \
	RadiusFilterWorkBuildingAssigner.cpp \
	LinearWorkBuildingAssigner.h \
	LinearWorkBuildingAssigner.cpp \
	ScheduleEntry.h \
	ScheduleEntry.cpp

schedule_generator_LDADD =

if GDAL
schedule_generator_LDFLAGS = -L$(GDAL)/lib
schedule_generator_LDADD += -lgdal
endif

model_validator_SOURCES = \
	shapefil.h \
	shpopen.c \
	shptree.c \
	dbfopen.c \
	ArgParser.cpp \
	ArgParser.h \
	Utilities.cpp \
	Utilities.h \
	XFigHelper.cpp \
	XFigHelper.h \
	Ring.h \
	Ring.cpp \
	PopRing.h \
	PopRing.cpp \
	ShapeFile.h \
	ShapeFile.cpp \
	Building.h \
	Building.cpp \
	PUMSHousehold.h \
	PUMSHousehold.cpp \
	PUMSPerson.h \
	PUMSPerson.cpp \
	Node.h \
	Node.cpp \
	Way.h \
	Way.cpp \
	OSMData.h \
	OSMData.cpp \
	ModelValidator.h\
	ModelValidator.cpp \
	ScheduleEntry.h \
	ScheduleEntry.cpp

model_validator_LDADD=
if GDAL
model_validator_LDFLAGS = -L$(GDAL)/lib
model_validator_LDADD += -lgdal
endif

# End of Makefile.am
