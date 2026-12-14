/*
 * SpectralBands.hpp
 *
 *  v6 spectralBands.xml (root node SpectralBands): the spectral intervals.
 */

#ifndef INCLUDE_INPUTS_STORAGE_SPECTRALBANDS_HPP_
#define INCLUDE_INPUTS_STORAGE_SPECTRALBANDS_HPP_

#include <string>
#include <vector>

#include "DartSAParameters.h"

namespace phsdata {

class SpectralInterval {
public:
	unsigned int bandNumber = 0;
	double meanLambda = 0.0;
	double deltaLambda = 0.0;
	int spectralDartMode = 0; // 0:Mode R; 1:Mode T+R; 2:Mode T
	int emissionLaw = -1; // only for spectralDartMode == 2 (0:Boltzmann; 1:Planck)

	void loadFromParameters(const std::string & prefix) {
		bandNumber = DartSAParameters::get<unsigned int>(prefix + ".bandNumber");
		meanLambda = DartSAParameters::get<double>(prefix + ".meanLambda");
		deltaLambda = DartSAParameters::get<double>(prefix + ".deltaLambda");
		spectralDartMode = DartSAParameters::get<int>(prefix + ".spectralDartMode");
		if (spectralDartMode == 2 && DartSAParameters::getNbOf(prefix + ".EmissionLawNode") > 0)
			emissionLaw = DartSAParameters::get<int>(prefix + ".EmissionLawNode.emissionLaw");
	}
};

class SpectralBands {
public:
	std::vector<SpectralInterval> intervals;

	void loadFromParameters(const std::string & prefix) {
		int count = DartSAParameters::getNbOf(prefix + ".SpectralIntervals.SpectralIntervalsProperties");
		for (int i = 0; i < count; ++i) {
			SpectralInterval interval;
			interval.loadFromParameters(prefix + ".SpectralIntervals.SpectralIntervalsProperties[" + std::to_string(i) + "]");
			intervals.push_back(interval);
		}
	}
};

}

#endif /* INCLUDE_INPUTS_STORAGE_SPECTRALBANDS_HPP_ */
