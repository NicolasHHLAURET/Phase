/*
 * PhaseIOSpectralBands.cpp
 *
 *  v6 reader for spectralBands.xml (root node SpectralBands) + the spectral
 *  band loader (band edges, emission laws, thermal flag) over genDTO._spectralBands.
 */

#include "PhaseDAO.hpp"

void PhaseDAO::parseSpectralBands(PhaseGeneralParametersDTO & genDTO) {
	DartSAParameters::openFile("spectralBands.xml");
	if (DartSAParameters::exists("SpectralBands"))
		genDTO._spectralBands.loadFromParameters("SpectralBands");
	DartSAParameters::terminate();
}

void PhaseDAO::loadSpectralBands(PhaseGeneralParametersDTO & genDTO) {
	genDTO.numberOfSpectralBands = genDTO._spectralBands.intervals.size();
	for (unsigned int i = 0; i < genDTO.numberOfSpectralBands; i++) {
		const phsdata::SpectralInterval & interval = genDTO._spectralBands.intervals[i];
		double meanLambda = interval.meanLambda;
		double deltaLambda = interval.deltaLambda;
		int domaineSpectralCourant = interval.spectralDartMode;
		int loiEmissionCourante = interval.emissionLaw;
		genDTO.spectralDomain.push_back(domaineSpectralCourant);

		double lowerBandWavelength = meanLambda - deltaLambda / 2;
		if (lowerBandWavelength < 0.25) {
			lowerBandWavelength = 0.25;
		}
		genDTO.lowerBandWavelength.push_back(lowerBandWavelength);
		genDTO.upperBandWavelength.push_back(meanLambda + deltaLambda / 2);
		if (domaineSpectralCourant == 1) {
			loiEmissionCourante = PLANCK;
		}
		genDTO.emissionLaw.push_back(loiEmissionCourante);
	}
	genDTO.isThermalEmissionEnabled = false;
	for (unsigned int bandIndex = 0; bandIndex < genDTO.numberOfSpectralBands; bandIndex++) {
		if (genDTO.spectralDomain[bandIndex] == PhaseGeneralParametersDTO::Thermal || genDTO.spectralDomain[bandIndex] == PhaseGeneralParametersDTO::VisibleAndThermal) { // mode T+R or T
			genDTO.isThermalEmissionEnabled = true;
		}
	}
}
