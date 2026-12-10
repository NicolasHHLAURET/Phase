/*
 * PhaseIOAtmosphere.cpp
 *
 *  v6 reader for atmosphere.xml (root node Atmosphere).
 */
#include "PhaseDAO.hpp"

void PhaseDAO::parseAtmosphere(PhaseGeneralParametersDTO & genDTO) {
	DartSAParameters::openFile("atmosphere.xml");
	if (DartSAParameters::exists("Atmosphere"))
		genDTO._atmosphere.loadFromParameters("Atmosphere");
	// Scene altitude comes from sceneGeometry.xml (parsed by parseSceneGeometry)
	genDTO._atmosphere.sceneAltitude = genDTO._sceneGeometry.altitude;
	DartSAParameters::terminate();
}
