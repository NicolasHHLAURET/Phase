/*
 * AirPhaseFunction.hpp
 *
 *  Created on: 1 juin 2012
 *      Author: lauretn
 */
#ifndef AIRPHASEFUNCTION_HPP_
#define AIRPHASEFUNCTION_HPP_
#include "AirPhaseFunctionFileLoader.hpp"
#include "AirHenleyGreenstein.hpp"
#include "AirRayleigh.hpp"
#include "inputs/storage/opticalMaterials/air/AirFunction.hpp"
#include "libDartBase.h"
#include "../../../../librairieDart/include/mapping/PhaseKeyMappingGenerator.hpp"
#include "PhaseProperty.hpp"

#if __cplusplus >= 201103L || defined(__GXX_EXPERIMENTAL_CXX0X__)
    #include <memory>
    using namespace std;
#else
    #include <boost/shared_ptr.hpp>
    using namespace boost;
#endif

class AirPhaseFunction {
private:
	shared_ptr<AirLaw> _airLaw;
	std::vector<double> _albedoPerBand;
	std::vector<double> _sigmaPerBand;

public:
	AirPhaseFunction() {}

	// Reads the phase-function file of a v6 fluid (databaseName/modelName and
	// the per-band multiplicative factors come from the phsdata storage) and
	// folds the multiplicative factors into _albedoPerBand/_sigmaPerBand.
	void readFileData(	const std::vector<double> & lambmin,
						const std::vector<double> & lambmax,
						const phsdata::AirFunction & airFunction);

	void computeTrapezeInterpolation(	const double & lowerBound,
										const double & upperBound,
										const unsigned int & numberOfValues,
										const unsigned int & numberOfColumns,
										const std::vector<std::vector<double> > & dataVector,
										std::vector<std::vector<double> > & savedData);

	void setAirLaw(const AirLaw & airLaw) {
		_airLaw = airLaw.clone();
	}
	void setSigmaPerBand(const std::vector<double> & sigmaParBand) {
		_sigmaPerBand = sigmaParBand;
	}
	void setAlbedoPerBand(const std::vector<double> & albedoPerBand) {
		_albedoPerBand = albedoPerBand;
	}
	double getSigmaForBand(const unsigned int & sbIndex) const {
		return _sigmaPerBand[sbIndex];
	}
	double getAlbedoForBand(const unsigned int & sbIndex) const {
		return _albedoPerBand[sbIndex];
	}
	const shared_ptr<AirLaw> getAirLaw() const {
		return _airLaw;
	}
};

#endif /* AIRPHASEFUNCTION_HPP_ */
