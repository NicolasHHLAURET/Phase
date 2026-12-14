/*
 * AirFunction.hpp
 *
 *  Fluid (air) phase function storage for the v6 format: one node per
 *  AirFunction under Materials.Volumes.AirMultiFunctions (see XMLTemplate v6).
 */

#ifndef INCLUDE_INPUTS_STORAGE_OPTICALMATERIALS_AIR_AIRFUNCTION_HPP_
#define INCLUDE_INPUTS_STORAGE_OPTICALMATERIALS_AIR_AIRFUNCTION_HPP_

#include <string>
#include <boost/optional.hpp>

#include "DartSAParameters.h"
#include "AirMultiplicativeFactor.hpp"

namespace phsdata {
class AirFunction {
public:
	std::string functionName = "undefined";
	unsigned int indexFunction = 0;
	boost::optional<std::string> databaseName;
	boost::optional<std::string> modelName;
	bool useMultiplicativeFactorForLUT = false;
	boost::optional<AirMultiplicativeFactorList> nodeMultiplicativeFactor;  // Child node

	void loadFromParameters(const std::string& prefix) {
		functionName = DartSAParameters::get<std::string>(prefix + ".functionName");
		indexFunction = DartSAParameters::get<unsigned int>(prefix + ".indexFunction");
		if (DartSAParameters::exists(prefix + ".databaseName"))
			databaseName = DartSAParameters::get<std::string>(prefix + ".databaseName");
		if (DartSAParameters::exists(prefix + ".modelName"))
			modelName = DartSAParameters::get<std::string>(prefix + ".modelName");
		if (DartSAParameters::exists(prefix + ".useMultiplicativeFactorForLUT"))
			useMultiplicativeFactorForLUT = DartSAParameters::get<bool>(prefix + ".useMultiplicativeFactorForLUT");
		if (useMultiplicativeFactorForLUT && DartSAParameters::getNbOf(prefix + ".AirFunctionNodeMultiplicativeFactorForLUT") > 0) {
			nodeMultiplicativeFactor = AirMultiplicativeFactorList();
			nodeMultiplicativeFactor->loadFromParameters(prefix + ".AirFunctionNodeMultiplicativeFactorForLUT");
		}
	}
};
}

#endif /* INCLUDE_INPUTS_STORAGE_OPTICALMATERIALS_AIR_AIRFUNCTION_HPP_ */
