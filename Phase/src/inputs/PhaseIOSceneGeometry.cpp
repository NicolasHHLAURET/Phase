/*
 * PhaseIOSceneGeometry.cpp
 *
 *  v6 reader for sceneGeometry.xml (root node SceneGeometry).
 */
#include "PhaseDAO.hpp"

void PhaseDAO::parseSceneGeometry(PhaseGeneralParametersDTO & genDTO) {
	if (DartSAParameters::exists("SceneGeometry"))
		genDTO._sceneGeometry.loadFromParameters("SceneGeometry");
}
