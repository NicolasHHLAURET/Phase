/*
 * SurfacesMaterials.hpp
 *
 *  Created on: 28 sept. 2026
 *      Author: lauretn
 */

#ifndef INCLUDE_INPUTS_STORAGE_OPTICALMATERIALS_SURFACESMATERIALS_HPP_
#define INCLUDE_INPUTS_STORAGE_OPTICALMATERIALS_SURFACESMATERIALS_HPP_

#include "lambertian/Lambertian.hpp"
#include "hapke/Hapke1981.hpp"
#include "hapke/Hapke2012.hpp"
#include "rpv/RPV.hpp"
#include "discreteBSDF/DiscreteBSDF.hpp"
#include "specular/Specular.hpp"
#include "mixed/Mixed.hpp"

namespace phsdata {
class SurfacesMaterials {
public:
std::vector<std::shared_ptr<SurfaceFunction> > surfaceOpticalFunctions;

unsigned int countOfType(const SurfaceFunction::Type & type) const {
	unsigned int count = 0;
	for (const std::shared_ptr<SurfaceFunction> & f : surfaceOpticalFunctions)
		if (f && f->getType() == type) ++count;
	return count;
}

// Smallest index not used by any function of the given type (0 if none):
// used to seed running counters (e.g. equivalent-lambertian names) above the
// real indices, which are unique per type but not necessarily contiguous.
unsigned int nextFreeIndexOfType(const SurfaceFunction::Type & type) const {
	unsigned int next = 0;
	for (const std::shared_ptr<SurfaceFunction> & f : surfaceOpticalFunctions)
		if (f && f->getType() == type && f->indexFunction >= next)
			next = f->indexFunction + 1;
	return next;
}

void loadFromParameters(const std::string& prefix) {
	// Lambertians
	if (DartSAParameters::getNbOf(prefix + ".LambertianMultiFunctions") > 0) {
		const std::string lambertiansPrefix = prefix + ".LambertianMultiFunctions";
		int count = DartSAParameters::getNbOf(lambertiansPrefix + ".LambertianMulti");
		for (int i = 0; i < count; ++i) {
			auto func = std::shared_ptr<SurfaceFunction>(new LambertianMulti());
			func->loadFromParameters(lambertiansPrefix + ".LambertianMulti[" + std::to_string(i) + "]");
			surfaceOpticalFunctions.push_back(func);
		}
	}
	// Hapke
	if (DartSAParameters::getNbOf(prefix + ".HapkeSpecularMultiFunctions") > 0) {
		const std::string hapkesPrefix = prefix + ".HapkeSpecularMultiFunctions";
		{
			// Hapke 1981
			int count = DartSAParameters::getNbOf(hapkesPrefix + ".HapkeSpecularMulti");
			for (int i = 0; i < count; ++i) {
				auto func = std::shared_ptr<SurfaceFunction>(new Hapke1981());
				func->loadFromParameters(hapkesPrefix + ".HapkeSpecularMulti[" + std::to_string(i) + "]");
				surfaceOpticalFunctions.push_back(func);
			}
		}
		{
			// Hapke 2012
			int count = DartSAParameters::getNbOf(hapkesPrefix + ".HapkeSpecularMulti2");
			for (int i = 0; i < count; ++i) {
				auto func = std::shared_ptr<SurfaceFunction>(new Hapke2012());
				func->loadFromParameters(hapkesPrefix + ".HapkeSpecularMulti2[" + std::to_string(i) + "]");
				surfaceOpticalFunctions.push_back(func);
			}
		}
	}
	// RPV
	if (DartSAParameters::getNbOf(prefix + ".RPVMultiFunctions") > 0) {
		const std::string rpvsPrefix = prefix + ".RPVMultiFunctions";
		int count = DartSAParameters::getNbOf(rpvsPrefix + ".RPVMulti");
		for (int i = 0; i < count; ++i) {
			auto func = std::shared_ptr<SurfaceFunction>(new RPVMulti());
			func->loadFromParameters(rpvsPrefix + ".RPVMulti[" + std::to_string(i) + "]");
			surfaceOpticalFunctions.push_back(func);
		}
	}
	// Discrete BSDF
	if (DartSAParameters::getNbOf(prefix + ".PhaseExternMultiFunctions") > 0) {
		const std::string dBSDFPrefix = prefix + ".PhaseExternMultiFunctions";
		int count = DartSAParameters::getNbOf(dBSDFPrefix + ".PhaseExtern");
		for (int i = 0; i < count; ++i) {
			auto func = std::shared_ptr<SurfaceFunction>(new DiscreteBSDF());
			func->loadFromParameters(dBSDFPrefix + ".PhaseExtern[" + std::to_string(i) + "]");
			surfaceOpticalFunctions.push_back(func);
		}
	}
	// Specular
	if (DartSAParameters::getNbOf(prefix + ".SpecularMultiFunctions") > 0) {
		const std::string spcularPrefix = prefix + ".SpecularMultiFunctions";
		int count = DartSAParameters::getNbOf(spcularPrefix + ".SpecularMulti");
		for (int i = 0; i < count; ++i) {
			auto func = std::shared_ptr<SurfaceFunction>(new Specular());
			func->loadFromParameters(spcularPrefix + ".SpecularMulti[" + std::to_string(i) + "]");
			surfaceOpticalFunctions.push_back(func);
		}
	}
	// Mixed
	if (DartSAParameters::getNbOf(prefix + ".MixedMultiFunctions") > 0) {
		const std::string spcularPrefix = prefix + ".MixedMultiFunctions";
		int count = DartSAParameters::getNbOf(spcularPrefix + ".MixedMulti");
		for (int i = 0; i < count; ++i) {
			auto func = std::shared_ptr<SurfaceFunction>(new Mixed());
			func->loadFromParameters(spcularPrefix + ".MixedMulti[" + std::to_string(i) + "]");
			surfaceOpticalFunctions.push_back(func);
		}
	}
}
};
}

#endif /* INCLUDE_INPUTS_STORAGE_OPTICALMATERIALS_SURFACESMATERIALS_HPP_ */
