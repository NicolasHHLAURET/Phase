/*
 * PhaseIOAtmosphere.cpp
 *
 *  v6 reader for atmosphere.xml (root node Atmosphere).
 */
#include "PhaseDAO.hpp"

void PhaseDAO::parseAtmosphere(PhaseGeneralParametersDTO & genDTO) {
	if (DartSAParameters::exists("Atmosphere"))
		genDTO._atmosphere.loadFromParameters("Atmosphere");
	// Scene altitude (v6: sceneGeometry.xml LatLon; v5 fallback: maket.xml)
	if (DartSAParameters::exists("SceneGeometry.LatLon.altitude")) {
		genDTO._atmosphere.sceneAltitude = DartSAParameters::get<double>("SceneGeometry.LatLon.altitude");
	} else if (DartSAParameters::exists("Maket.LatLon.altitude")) {
		genDTO._atmosphere.sceneAltitude = DartSAParameters::get<double>("Maket.LatLon.altitude");
	}
}
