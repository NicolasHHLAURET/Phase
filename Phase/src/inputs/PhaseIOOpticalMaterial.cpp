/*
 * PhaseIOEmissionMaterial.cpp
 *
 *  Created on: 22 sept. 2026
 *      Author: lauretn
 */
#include "PhaseDAO.hpp"

#include <string>
#include <stdexcept>
#include <sstream>
#include <iostream>
#include <set>
#include <map>
#include <climits>

void PhaseDAO::parseOpticalMaterials(PhaseGeneralParametersDTO & genDTO) {
	if (DartSAParameters::getNbOf("Materials.Surfaces") > 0)
		genDTO._surfaceMaterials.loadFromParameters("Materials.Surfaces");
	if (DartSAParameters::getNbOf("Materials.Volumes") > 0)
		genDTO._volumesMaterials.loadFromParameters("Materials.Volumes");
	if (DartSAParameters::getNbOf("Materials.Types") > 0)
		genDTO._types.loadFromParameters("Materials.Types");
	if (DartSAParameters::exists("Materials.useCombinedYield"))
		genDTO._volumesMaterials.useCombinedYield = DartSAParameters::get<bool>("Materials.useCombinedYield");
}

namespace {
// Fool's guard: reassigns invalid (UINT_MAX, i.e. the XML -1 placeholder) or
// duplicated indexFunction values to the smallest unused index of the group.
// The first occurrence of a duplicated index keeps it. Indices only need to be
// unique within a material group (type), not contiguous.
template <typename T>
void validateIndexGroup(const std::string & groupName, const std::vector<T *> & items) {
	std::set<unsigned int> used;
	for (T * item : items) {
		if (!item)
			continue;
		const unsigned int index = item->indexFunction;
		if (index != UINT_MAX && used.insert(index).second)
			continue; // valid and unique so far
		unsigned int next = 0;
		while (used.count(next))
			++next;
		std::cerr << "Warning: " << groupName << " '" << item->functionName << "' has invalid or duplicated indexFunction "
				<< index << " -> reassigned to " << next << std::endl;
		item->indexFunction = next;
		used.insert(next);
	}
}

std::string surfaceTypeName(phsdata::SurfaceFunction::Type type) {
	switch (type) {
	case phsdata::SurfaceFunction::Type::Lambertian: return "Lambertian";
	case phsdata::SurfaceFunction::Type::Hapke1981: return "Hapke1981";
	case phsdata::SurfaceFunction::Type::Hapke2012: return "Hapke2012";
	case phsdata::SurfaceFunction::Type::RPV: return "RPV";
	case phsdata::SurfaceFunction::Type::DiscreteBSDF: return "DiscreteBSDF";
	case phsdata::SurfaceFunction::Type::Specular: return "Specular";
	case phsdata::SurfaceFunction::Type::Mixed: return "Mixed";
	}
	return "Unknown";
}
}

void PhaseDAO::validateMaterialIndices(PhaseGeneralParametersDTO & genDTO) {
	// Surface materials: uniqueness per type.
	std::map<phsdata::SurfaceFunction::Type, std::vector<phsdata::SurfaceFunction *> > byType;
	for (const std::shared_ptr<phsdata::SurfaceFunction> & f : genDTO._surfaceMaterials.surfaceOpticalFunctions)
		if (f)
			byType[f->getType()].push_back(f.get());
	for (const auto & entry : byType)
		validateIndexGroup(surfaceTypeName(entry.first), entry.second);

	// Volume materials: one group each.
	std::vector<phsdata::UnderstoryMulti *> understory;
	for (const std::shared_ptr<phsdata::UnderstoryMulti> & f : genDTO._volumesMaterials.understoryMultiFunctions)
		if (f)
			understory.push_back(f.get());
	validateIndexGroup("UnderstoryMulti", understory);

	std::vector<phsdata::AirFunction *> air;
	for (const std::shared_ptr<phsdata::AirFunction> & f : genDTO._volumesMaterials.airMultiFunctions)
		if (f)
			air.push_back(f.get());
	validateIndexGroup("AirFunction", air);
}
