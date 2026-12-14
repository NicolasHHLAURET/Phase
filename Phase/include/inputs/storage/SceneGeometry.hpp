/*
 * SceneGeometry.hpp
 *
 *  v6 sceneGeometry.xml (root node SceneGeometry). Only the parts Phase needs
 *  for now: LatLon altitude, Trees.TreeGeneralOptions, Plots.
 */

#ifndef INCLUDE_INPUTS_STORAGE_SCENE_GEOMETRY_HPP_
#define INCLUDE_INPUTS_STORAGE_SCENE_GEOMETRY_HPP_

#include <string>
#include <vector>

#include "DartSAParameters.h"

namespace phsdata {

class SceneGeometryPlot {
public:
	unsigned int plotType = 0;
	int trianglePlotRepresentation = 0;

	void loadFromParameters(const std::string & prefix) {
		plotType = DartSAParameters::get<unsigned int>(prefix + ".plotType");
		if (DartSAParameters::getNbOf(prefix + ".PlotVegetationProperties") > 0)
			trianglePlotRepresentation = DartSAParameters::get<int>(prefix + ".PlotVegetationProperties.trianglePlotRepresentation");
	}
};

class SceneGeometry {
public:
	double altitude = 0.0;
	bool triangleTreeRepresentation = false;
	bool addExtraPlotsTextFile = false;
	std::string extraPlotsFileName;
	std::vector<SceneGeometryPlot> plots;

	void loadFromParameters(const std::string & prefix) {
		if (DartSAParameters::exists(prefix + ".LatLon.altitude")) {
			altitude = DartSAParameters::get<double>(prefix + ".LatLon.altitude");
		}
		if (DartSAParameters::getNbOf(prefix + ".Trees.TreeGeneralOptions") > 0)
			triangleTreeRepresentation = DartSAParameters::get<bool>(prefix + ".Trees.TreeGeneralOptions.triangleTreeRepresentation");
		if (DartSAParameters::getNbOf(prefix + ".Plots") > 0) {
			const std::string plotsPrefix = prefix + ".Plots";
			addExtraPlotsTextFile = DartSAParameters::get<bool>(plotsPrefix + ".addExtraPlotsTextFile");
			if (DartSAParameters::getNbOf(plotsPrefix + ".ExtraPlotsTextFileDefinition") > 0)
				extraPlotsFileName = DartSAParameters::get<std::string>(plotsPrefix + ".ExtraPlotsTextFileDefinition.extraPlotsFileName");
			int count = DartSAParameters::getNbOf(plotsPrefix + ".Plot");
			for (int i = 0; i < count; ++i) {
				SceneGeometryPlot plot;
				plot.loadFromParameters(plotsPrefix + ".Plot[" + std::to_string(i) + "]");
				plots.push_back(plot);
			}
		}
	}
};

}

#endif /* INCLUDE_INPUTS_STORAGE_SCENE_GEOMETRY_HPP_ */
