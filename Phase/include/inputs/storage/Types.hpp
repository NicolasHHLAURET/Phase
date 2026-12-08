/*
 * Types.hpp
 *
 *  Material types for the v6 format: Materials.Types of materials.xml.
 *  indexTypeLink values stored elsewhere (sources, atmosphere, sensors,
 *  object3d, sceneGeometry) are index-links into this list (indexType == ID).
 */

#ifndef INCLUDE_INPUTS_STORAGE_TYPES_HPP_
#define INCLUDE_INPUTS_STORAGE_TYPES_HPP_

#include <string>
#include <vector>

#include "DartSAParameters.h"

namespace phsdata {

class MaterialType {
public:
	unsigned int indexType = 0;
	std::string typeName;

	void loadFromParameters(const std::string & prefix) {
		indexType = DartSAParameters::get<unsigned int>(prefix + ".indexType");
		typeName = DartSAParameters::get<std::string>(prefix + ".typeName");
	}
};

class Types {
public:
	std::vector<MaterialType> types;

	const MaterialType* findByIndexType(unsigned int indexType) const {
		for (const MaterialType & type : types)
			if (type.indexType == indexType)
				return &type;
		return nullptr;
	}

	void loadFromParameters(const std::string & prefix) {
		int count = DartSAParameters::getNbOf(prefix + ".Type");
		for (int i = 0; i < count; ++i) {
			MaterialType type;
			type.loadFromParameters(prefix + ".Type[" + std::to_string(i) + "]");
			types.push_back(type);
		}
	}
};

}

#endif /* INCLUDE_INPUTS_STORAGE_TYPES_HPP_ */
