/*
 * Products.hpp
 *
 *  v6 products.xml (root node Products): the exclusive additionnalProduct mode
 *  (0:None;1:Polarization;2:Fluorescence;3:Jacobian -- Jacobian is equivalent to
 *  None for the Phase module) and the fluorescence product switches.
 */

#ifndef INCLUDE_INPUTS_STORAGE_PRODUCTS_HPP_
#define INCLUDE_INPUTS_STORAGE_PRODUCTS_HPP_

#include <string>

#include "DartSAParameters.h"

namespace phsdata {

class Products {
public:
	int additionnalProduct = 0; // 0:None; 1:Polarization; 2:Fluorescence; 3:Jacobian
	bool useFluorescenceProducts = false;
	bool useFluorescenceFile = false;
	std::string fluorescenceFileName;

	void loadFromParameters(const std::string & prefix) {
		if (DartSAParameters::exists(prefix + ".SensorProducts.additionnalProduct"))
			additionnalProduct = DartSAParameters::get<int>(prefix + ".SensorProducts.additionnalProduct");
		if (DartSAParameters::getNbOf(prefix + ".FluorescenceProducts") > 0) {
			const std::string fluoPrefix = prefix + ".FluorescenceProducts";
			useFluorescenceProducts = DartSAParameters::get<bool>(fluoPrefix + ".useFluorescenceProducts");
			if (useFluorescenceProducts && DartSAParameters::getNbOf(fluoPrefix + ".FluorescenceYieldsPerTriangle") > 0) {
				const std::string triPrefix = fluoPrefix + ".FluorescenceYieldsPerTriangle";
				useFluorescenceFile = DartSAParameters::get<bool>(triPrefix + ".useFluorescenceFile");
				if (useFluorescenceFile && DartSAParameters::getNbOf(triPrefix + ".FluorescenceYieldsPerTriangleFile") > 0)
					fluorescenceFileName = DartSAParameters::get<std::string>(triPrefix + ".FluorescenceYieldsPerTriangleFile.fluorescenceFileName");
			}
		}
	}
};

}

#endif /* INCLUDE_INPUTS_STORAGE_PRODUCTS_HPP_ */
