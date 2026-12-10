/*
 * Settings.hpp
 *
 *  v6 settings.xml (root node Settings): engine-level settings (nbThreads etc.).
 */

#ifndef INCLUDE_INPUTS_STORAGE_SETTINGS_HPP_
#define INCLUDE_INPUTS_STORAGE_SETTINGS_HPP_

#include "DartSAParameters.h"

namespace phsdata {

class Settings {
public:
	unsigned int nbThreads = 1;

	void loadFromParameters(const std::string & prefix) {
		if (DartSAParameters::exists(prefix + ".nbThreads"))
			nbThreads = DartSAParameters::get<unsigned int>(prefix + ".nbThreads");
	}
};

}

#endif /* INCLUDE_INPUTS_STORAGE_SETTINGS_HPP_ */
