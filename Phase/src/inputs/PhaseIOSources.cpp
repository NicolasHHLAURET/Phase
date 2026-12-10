/*
 * PhaseIOSources.cpp
 *
 *  v6 reader for sources.xml (root node Sources); for now only the
 *  PrimaryIlluminationSource / NodeIlluminationMode subtree used by the
 *  irradiance loading.
 */
#include "PhaseDAO.hpp"

void PhaseDAO::parseSources(PhaseGeneralParametersDTO & genDTO) {
	DartSAParameters::openFile("sources.xml");
	if (DartSAParameters::exists("Sources"))
		genDTO._sources.loadFromParameters("Sources");
	DartSAParameters::terminate();
}
