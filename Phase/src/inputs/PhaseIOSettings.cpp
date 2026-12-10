/*
 * PhaseIOSettings.cpp
 *
 *  v6 reader for settings.xml (root node Settings).
 */
#include "PhaseDAO.hpp"

void PhaseDAO::parseSettings(PhaseGeneralParametersDTO & genDTO) {
	if (DartSAParameters::exists("Settings"))
		genDTO._settings.loadFromParameters("Settings");
}
