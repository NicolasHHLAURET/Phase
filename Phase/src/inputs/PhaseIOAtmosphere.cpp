/*
 * PhaseIOAtmosphere.cpp
 *
 *  v6 reader for atmosphere.xml (root node Atmosphere).
 */
#include "PhaseDAO.hpp"

void PhaseDAO::parseAtmosphere(PhaseGeneralParametersDTO & genDTO) {
	if (DartSAParameters::exists("Atmosphere"))
		genDTO._atmosphere.loadFromParameters("Atmosphere");
}
