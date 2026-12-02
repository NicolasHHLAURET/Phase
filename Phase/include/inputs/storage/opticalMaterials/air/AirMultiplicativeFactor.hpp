/*
 * AirMultiplicativeFactor.hpp
 *
 *  Multiplicative factors of one fluid (air) function: same layout as the
 *  lambertian/understory ones, but with albedo/sigma/multiplicativeFactor1-3
 *  instead of the reflectance/transmittance factors (see XMLTemplate v6,
 *  AirFunction subtree under Materials.Volumes.AirMultiFunctions).
 */

#ifndef INCLUDE_INPUTS_STORAGE_OPTICALMATERIALS_AIR_AIRMULTIPLICATIVEFACTOR_HPP_
#define INCLUDE_INPUTS_STORAGE_OPTICALMATERIALS_AIR_AIRMULTIPLICATIVEFACTOR_HPP_

#include <string>
#include <vector>
#include <memory>
#include <boost/optional.hpp>

#include "../MultiplicativeFactor.hpp"

namespace phsdata {
class AirMultiplicativeFactor: public MultiplicativeFactor {
public:
	double albedo = 1.;
	double sigma = 1.;
	double multiplicativeFactor1 = 1.;
	double multiplicativeFactor2 = 1.;
	double multiplicativeFactor3 = 1.;

	void loadFromParameters(const std::string& prefix) override {
		MultiplicativeFactor::loadFromParameters(prefix);  // Load shared fields
		albedo = DartSAParameters::get<double>(prefix + ".albedo");
		sigma = DartSAParameters::get<double>(prefix + ".sigma");
		multiplicativeFactor1 = DartSAParameters::get<double>(prefix + ".multiplicativeFactor1");
		multiplicativeFactor2 = DartSAParameters::get<double>(prefix + ".multiplicativeFactor2");
		multiplicativeFactor3 = DartSAParameters::get<double>(prefix + ".multiplicativeFactor3");
	}
};

class AirMultiplicativeFactorList: public MultiplicativeFactorList {
public:
	void loadFromParameters(const std::string& prefix) override {
		MultiplicativeFactorList::loadFromParameters(prefix);  // Load shared fields

		// Load repeated nodes (AirFunctionMultiplicativeFactorForLUT[0], [1], ...)
		int count = DartSAParameters::getNbOf(prefix + ".AirFunctionMultiplicativeFactorForLUT");
		for (int i = 0; i < count; ++i) {
			auto factor = std::make_shared<AirMultiplicativeFactor>();
			factor->loadFromParameters(prefix + ".AirFunctionMultiplicativeFactorForLUT[" + std::to_string(i) + "]");
			factors.push_back(factor);
		}
	}
};
}

#endif /* INCLUDE_INPUTS_STORAGE_OPTICALMATERIALS_AIR_AIRMULTIPLICATIVEFACTOR_HPP_ */
