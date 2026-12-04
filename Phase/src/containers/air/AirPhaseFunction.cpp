/*
 * AirPhaseFunction.cpp
 *
 *  Created on: 19 févr. 2016
 *      Author: lauretn
 */

#include "../../../include/containers/air/AirPhaseFunction.hpp"

void AirPhaseFunction::readFileData(	const vector<double> & lambmin,
						const vector<double> & lambmax,
						const phsdata::AirFunction & airFunction) {
	const unsigned int numberOfSpectralValues = lambmin.size();
	if (_airLaw) {
		_airLaw.reset();
	}
	AirPhaseFunctionFileLoader fileData;
	const std::string database = airFunction.databaseName ? *airFunction.databaseName : "";
	const std::string parametersFilePath = airFunction.modelName ? *airFunction.modelName : "None";
	string databaseFilePath = DartEnv::getDatabasePath(database);
	if (databaseFilePath.compare("") != 0) {
		databaseFilePath += database;
	}
	cout << "   -> Processing : " << parametersFilePath << endl;
	if (fileData.loadFile(databaseFilePath, parametersFilePath)) {
		vector<vector<double> > integratedValuesPerUserSpectralBand(numberOfSpectralValues);
		vector<vector<double> > interpolationTransferObject(fileData.getNumberOfValues() + 2, vector<double>(fileData.getNumberOfColumns(), 0));

		_albedoPerBand.resize(numberOfSpectralValues);
		_sigmaPerBand.resize(numberOfSpectralValues);
		vector<double> albedoMultiplicativeFactorPerBand(numberOfSpectralValues, 1.);
		vector<double> sigmaMultiplicativeFactorPerBand(numberOfSpectralValues, 1.);
		vector<double> parameter1MultiplicativeFactorPerBand(numberOfSpectralValues, 1.);
		vector<double> parameter2MultiplicativeFactorPerBand(numberOfSpectralValues, 1.);
		vector<double> parameter3MultiplicativeFactorPerBand(numberOfSpectralValues, 1.);
		if (airFunction.useMultiplicativeFactorForLUT && airFunction.nodeMultiplicativeFactor) {
			// One factor per spectral band (producer guarantee, same convention as
			// the lambertian/foliar multiplicative factors).
			const std::vector<std::shared_ptr<phsdata::MultiplicativeFactor> > & factors = airFunction.nodeMultiplicativeFactor->factors;
			for (unsigned int band = 0; band < numberOfSpectralValues && band < factors.size(); ++band) {
				const phsdata::AirMultiplicativeFactor & factor = static_cast<const phsdata::AirMultiplicativeFactor &>(*factors[band]);
				albedoMultiplicativeFactorPerBand[band] = factor.albedo;
				sigmaMultiplicativeFactorPerBand[band] = factor.sigma;
				parameter1MultiplicativeFactorPerBand[band] = factor.multiplicativeFactor1;
				parameter2MultiplicativeFactorPerBand[band] = factor.multiplicativeFactor2;
				parameter3MultiplicativeFactorPerBand[band] = factor.multiplicativeFactor3;
			}
		}

		for (unsigned int spectralBandIndex = 0; spectralBandIndex < numberOfSpectralValues; spectralBandIndex++) {
			integratedValuesPerUserSpectralBand[spectralBandIndex].resize(fileData.getNumberOfColumns());
			this->computeTrapezeInterpolation(lambmin[spectralBandIndex], lambmax[spectralBandIndex], fileData.getNumberOfValues(),
					fileData.getNumberOfColumns(), fileData.getValuesPerBand(), interpolationTransferObject);
			_sigmaPerBand[spectralBandIndex] = interpolationTransferObject[fileData.getNumberOfValues() + 1][1];
			_albedoPerBand[spectralBandIndex] = interpolationTransferObject[fileData.getNumberOfValues() + 1][2];
			// Fold the multiplicative factors into the per-band values (same
			// as the parameter factors below when building the AirLaw).
			_sigmaPerBand[spectralBandIndex] *= sigmaMultiplicativeFactorPerBand[spectralBandIndex];
			_albedoPerBand[spectralBandIndex] *= albedoMultiplicativeFactorPerBand[spectralBandIndex];
			for (unsigned int i = 0; i < interpolationTransferObject.back().size(); ++i) {
				integratedValuesPerUserSpectralBand[spectralBandIndex][i] = interpolationTransferObject.back()[i];
			}
		}
		if (fileData.getLaw().compare("Rayleigh") == 0) {
			// Instance of a Rayleigh Law
			_airLaw = shared_ptr<AirLaw>(new AirRayleigh());
			AirRayleigh & airRayleigh = static_cast<AirRayleigh &>(*_airLaw);
			for (unsigned int spectralBandIndex = 0; spectralBandIndex < integratedValuesPerUserSpectralBand.size(); spectralBandIndex++) {
				airRayleigh.addCoefficient(
						CoefficientRayleigh(
								integratedValuesPerUserSpectralBand[spectralBandIndex][3] * parameter1MultiplicativeFactorPerBand[spectralBandIndex],
								integratedValuesPerUserSpectralBand[spectralBandIndex][4] * parameter2MultiplicativeFactorPerBand[spectralBandIndex]));
			}
		} else if (fileData.getLaw().compare("HenyeyGreenstein") == 0) {
			// Instance of a HenleyGreenstein Law
			_airLaw = shared_ptr<AirLaw>(new AirHenleyGreenstein());
			AirHenleyGreenstein & airHenleyGreenstein = static_cast<AirHenleyGreenstein &>(*_airLaw);
			for (unsigned int spectralBandIndex = 0; spectralBandIndex < integratedValuesPerUserSpectralBand.size(); spectralBandIndex++) {
				airHenleyGreenstein.addCoefficient(
						CoefficientHenleyGreenstein(
								integratedValuesPerUserSpectralBand[spectralBandIndex][3] * parameter1MultiplicativeFactorPerBand[spectralBandIndex],
								integratedValuesPerUserSpectralBand[spectralBandIndex][4] * parameter2MultiplicativeFactorPerBand[spectralBandIndex],
								integratedValuesPerUserSpectralBand[spectralBandIndex][5] * parameter3MultiplicativeFactorPerBand[spectralBandIndex]));
			}
		}
	} else {
		cerr << "An error occurred during the reading of " << databaseFilePath << endl;
	}
}

void AirPhaseFunction::computeTrapezeInterpolation(	const double & lowerBound,
									const double & upperBound,
									const unsigned int & numberOfValues,
									const unsigned int & numberOfColumns,
									const vector<vector<double> > & dataVector,
									vector<vector<double> > & savedData) {
	double factorLower;
	double factorUpper;
	double distanceFromLowerToUpper;
	double interpolatedValue;

	if (dataVector[numberOfValues - 1][0] <= lowerBound) {
		cout << "Maximum wavelength in table is inferior to the lower bound" << endl;
		for (unsigned int column = 1; column < numberOfColumns; column++) {
			savedData[numberOfValues + 1][column] = dataVector[numberOfValues - 1][column];
		}
		return;
	}
	if (dataVector[0][0] >= upperBound) {
		cout << "Minimum wavelength in table is superior to the upper bound" << endl;
		for (unsigned int column = 1; column < numberOfColumns; column++) {
			savedData[numberOfValues + 1][column] = dataVector[0][column];
		}
		return;
	}
	if (numberOfValues == 2) {
		double meanWavelength = 0.5 * (upperBound + lowerBound);
		distanceFromLowerToUpper = dataVector[1][0] - dataVector[0][0];
		factorLower = (dataVector[1][0] - meanWavelength) / distanceFromLowerToUpper;
		factorUpper = (meanWavelength - dataVector[0][0]) / distanceFromLowerToUpper;
		for (unsigned int column = 0; column < numberOfColumns; column++) {
			interpolatedValue = factorLower * dataVector[0][column] + factorUpper * dataVector[1][column];
			savedData[numberOfValues + 1][column] = interpolatedValue;
		}
		return;
	}
	unsigned int tableBegining = 0;
	while (dataVector[tableBegining + 1][0] <= lowerBound) {
		tableBegining++;
	}
	unsigned int tableEnding = tableBegining;
	while (tableEnding < numberOfValues && dataVector[tableEnding][0] <= upperBound) {
		for (unsigned int column = 0; column < numberOfColumns; column++) {
			savedData[tableEnding - tableBegining][column] = dataVector[tableEnding][column];
		}
		tableEnding++;
	}
    if(tableEnding >= numberOfValues) tableEnding = numberOfValues - 1;
	if (tableBegining == tableEnding) {
		for (unsigned int column = 1; column < numberOfColumns; column++) {
			savedData[numberOfValues + 1][column] = dataVector[tableEnding][column];
		}
		return;
	}
	if (tableEnding - tableBegining == 1) {
		for (unsigned int column = 1; column < numberOfColumns; column++) {
			savedData[numberOfValues + 1][column] = savedData[0][column];
		}
		return;
	}
	unsigned int lastSavedValue = tableEnding - tableBegining;
	for (unsigned int column = 0; column < numberOfColumns; column++) {
		savedData[lastSavedValue][column] = dataVector[tableEnding][column];
	}

	// Interpolation lowerBound upperBound
	distanceFromLowerToUpper = savedData[1][0] - savedData[0][0];
	factorLower = (savedData[1][0] - lowerBound) / distanceFromLowerToUpper;
	factorUpper = (lowerBound - savedData[0][0]) / distanceFromLowerToUpper;
	for (unsigned int column = 0; column < numberOfColumns; column++) {
		interpolatedValue = factorLower * savedData[0][column] + factorUpper * savedData[1][column];
		savedData[0][column] = interpolatedValue;
	}
	distanceFromLowerToUpper = savedData[lastSavedValue][0] - savedData[lastSavedValue - 1][0];
	factorLower = (savedData[lastSavedValue][0] - upperBound) / distanceFromLowerToUpper;
	factorUpper = (upperBound - savedData[lastSavedValue - 1][0]) / distanceFromLowerToUpper;
	for (unsigned int column = 0; column < numberOfColumns; column++) {
		interpolatedValue = factorLower * savedData[lastSavedValue - 1][column] + factorUpper * savedData[lastSavedValue][column];
		savedData[lastSavedValue][column] = interpolatedValue;
	}
	//compute mean value
	for (unsigned int column = 1; column < numberOfColumns; column++) {
		savedData[numberOfValues + 1][column] = 0;
	}
	for (unsigned int value = 0; value < lastSavedValue; value++) {
		for (unsigned int column = 1; column < numberOfColumns; column++) {
			savedData[numberOfValues + 1][column] += 0.5 * (savedData[value][column] + savedData[value + 1][column])
					* (savedData[value + 1][0] - savedData[value][0]);
		}
	}
	if (upperBound > lowerBound) {
		for (unsigned int column = 1; column < numberOfColumns; column++) {
			savedData[numberOfValues + 1][column] /= (upperBound - lowerBound);
		}
	}
}
