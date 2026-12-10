/*
 * PhaseIOSettings.cpp
 *
 *  v6 reader for settings.xml (root node Settings).
 */
#include "PhaseDAO.hpp"

void PhaseDAO::parseSettings(PhaseGeneralParametersDTO & genDTO) {
	DartSAParameters::openFile("settings.xml");
	if (DartSAParameters::exists("Settings"))
		genDTO._settings.loadFromParameters("Settings");
	DartSAParameters::terminate();
}
