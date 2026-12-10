/*
 * Atmosphere.hpp
 *
 *  Atmosphere storage for the v6 format: root node Atmosphere of
 *  atmosphere.xml (see XMLTemplate v6).
 */

#ifndef INCLUDE_INPUTS_STORAGE_ATMOSPHERE_HPP_
#define INCLUDE_INPUTS_STORAGE_ATMOSPHERE_HPP_

#include <cmath>
#include <iostream>
#include <string>
#include <vector>

#include "DartSAParameters.h"
#include "DirectionSetLink.hpp"

struct HenyeyGreensteinParameters {
	double g1;
	double g2;
	double a;
};

namespace phsdata {

class AtmosphereAerosol {
public:
	std::string databaseName;
	std::string aerosolsModelName;
	std::string aerosolCumulativeModelName;
	std::string hgParametersModelName;
	double aerosolOptDepthFactor = 1.0;
	unsigned int minimumNumberOfDivisions = 2;

	void loadFromParameters(const std::string & prefix) {
		if (DartSAParameters::exists(prefix + ".databaseName"))
			databaseName = DartSAParameters::get<std::string>(prefix + ".databaseName");
		aerosolsModelName = DartSAParameters::get<std::string>(prefix + ".aerosolsModelName");
		aerosolCumulativeModelName = DartSAParameters::get<std::string>(prefix + ".aerosolCumulativeModelName");
		hgParametersModelName = DartSAParameters::get<std::string>(prefix + ".hgParametersModelName");
		aerosolOptDepthFactor = DartSAParameters::get<double>(prefix + ".aerosolOptDepthFactor");
		if (DartSAParameters::exists(prefix + ".minimumNumberOfDivisions"))
			minimumNumberOfDivisions = DartSAParameters::get<unsigned int>(prefix + ".minimumNumberOfDivisions");
	}
};

class Atmosphere {
public:
	int transferTOAtoBOA = 0;
	unsigned int indexTypeLink = 0;

	// Branch transfer_TOAtoBOA == 1
	bool atmosphereBOAIAenabled = false;
	double gas_u = 0.5;
	double aerosols_u = 0.16667;

	// Branch transfer_TOAtoBOA != 2
	double atmosphericApparentTemperature = 288.0;

	// Branch transfer_TOAtoBOA != 0
	int typeOfAtmosphere = 0;
	bool isRadiativeTransfertInBottomAtmosphereDefined = false;

	// typeOfAtmosphere == 0 (user-defined optical properties)
	double aerosolScaleFactor = 0.0;
	double aerosolOpticalDepth = 0.0;
	double aerosolAlbedo = 0.0;
	double g1 = 0.0;
	double g2 = 0.0;
	double a_HG = 0.0;
	double gasOpticalDepth = 0.0;
	double gasScaleFactor = 0.0;
	double transmittanceOfGases = 0.0;
	bool courbureTerre = false;
	bool pointMilieu = false;
	std::string atmosphereTemperatureFileName;

	// typeOfAtmosphere == 1 (atmospheric database)
	std::string databaseName;
	std::string gasModelName;
	std::string gasCumulativeModelName;
	std::string temperatureModelName;
	double co2MixRate = 0.0;
	bool scaleOtherGases = false;
	double coMulFactor = 1.0;
	double ch4MulFactor = 1.0;
	double n2oMulFactor = 1.0;
	double o2MulFactor = 1.0;
	double n2MulFactor = 1.0;
	double o3MulFactor = 1.0;
	double nh3MulFactor = 1.0;
	double noMulFactor = 1.0;
	double no2MulFactor = 1.0;
	double so2MulFactor = 1.0;
	double hno3MulFactor = 1.0;
	double othersMulFactor = 1.0;
	double scatMulFactor = 1.0;
	bool precipitableWaterAmountCkeckbox = false;
	int defWaterAmount = 0;
	double mulFactorH2O = 1.0;
	double amountGPerCm2 = 0.0;
	double amountAtmCm = 0.0;
	double densityAtmCmPerKm = 0.0;
	double waterAltitude = 0.0;
	double relativeHumidity = 0.0;
	double waterTemperature = 0.0;
	bool redefTemperature = false;
	double redefTemp = 0.0;
	double redefAltitude = 0.0;

	std::vector<AtmosphereAerosol> aerosols;

	// Branch transfer_TOAtoBOA == 2
	unsigned int atmosphericRadiativeTransfer = 0;
	double atmosphericApparentTemperature = 0.0;
	DirectionSetLink directionSetLink;
	bool hasImportedTransferFunctionsFile = false;
	double heightOfSensor = 0.0;
	double zAI = 0.0;
	double hCFAI = 0.0;
	double zHA = 0.0;
	double hCFHA = 0.0;

	// Runtime/derived values (not read from XML), filled by processingAtmosphere
	// and the atmosphere writers. The legacy AtmosphereParameters struct was
	// deleted in item 54; all its former users read this struct now.
	bool fullyPrecomputed = false;
	int numberOfAbsorbingGas = 0;
	double hgG1 = 0.0;
	double hgG2 = 0.0;
	double hgA = 0.0;
	std::vector<HenyeyGreensteinParameters> henleyGreensteinParameters; // per-aerosol, DB-filled
	bool aerosolProfil = true;
	double mus = 0.0;
	double muPrimeGaz = 0.0;
	double muPrimeAerosols = 0.0;
	double mPrimeGaz = 0.0;
	double mPrimeAerosols = 0.0;
	std::vector<double> mPrimeGazPerDirection;
	std::vector<double> mPrimeAerosolsPerDirection;

	// Scene altitude (v6: sceneGeometry.xml LatLon; v5 fallback: maket.xml)
	double sceneAltitude = 0.0;

	// Water runtime state (computed from the atmospheric database, not from XML)
	std::string userDefinedWaterTable;
	std::string userDefinedWaterTableFollowing;
	double userDefinedWaterFactor = 0.0;
	double userDefinedWaterFactorFollowing = 0.0;
	bool userDefinedWaterIsLowerThanFirstDBValue = false;
	double ref_amount_H2O_atm_cm = 0.0;
	double ref_amount_H2O_g_per_cm2 = 0.0;
	double ref_density_H2O_atm_cm_per_km_0 = 0.0;
	double ref_density_H2O_atm_cm_per_km_1 = 0.0;
	double ref_temp_K_0 = 0.0;
	double ref_temp_K_1 = 0.0;

	void processMulFactorForH2O() {
		switch (defWaterAmount) {
		case 0: //define by multiplicative factor
			return;
		case 1: //define by amount in g/cm2
			mulFactorH2O = amountGPerCm2 / ref_amount_H2O_g_per_cm2;
			break;
		case 2: //define by amount in atm-cm
			mulFactorH2O = amountAtmCm / ref_amount_H2O_atm_cm;
			break;
		case 3: //define by density in atm-cm/km
			mulFactorH2O = densityAtmCmPerKm / linearInterpolateDensity_Atm_cm_per_km(waterAltitude);
			break;
		case 4: //define by relative humidity
		{
			double pressure_saturation_H2O = 6.112 * exp((17.62 * (waterTemperature - 273.15)) / (243.12 + waterTemperature - 273.15));
			double pressure_H2O = relativeHumidity / 100 * pressure_saturation_H2O;
			double density_km_per_m3 = pressure_H2O * 216.67 / waterTemperature / 1000;
			double density_mol_per_cm3 = density_km_per_m3 / 18000;
			double density_mol_per_cm2_per_km = density_mol_per_cm3 * 100 * 1000;
			double cal_density_atm_cm_per_km = density_mol_per_cm2_per_km / 2.69e19;
			mulFactorH2O = cal_density_atm_cm_per_km / linearInterpolateDensity_Atm_cm_per_km(waterAltitude);
		}
			break;
		default:
			mulFactorH2O = 1;
			std::cout << "Option water vapour amount not defined..." << std::endl;
			break;
		}
		std::cout << "H2O scale factor: " << mulFactorH2O << std::endl;
	}

	double linearInterpolateDensity_Atm_cm_per_km(double const& altitude) const {
		return (ref_density_H2O_atm_cm_per_km_1 - ref_density_H2O_atm_cm_per_km_0) / 1000 * altitude + ref_density_H2O_atm_cm_per_km_0;
	}

	double linearInterpolateTemperature(double const& altitude) const {
		return (ref_temp_K_1 - ref_temp_K_0) / 1000 * altitude + ref_temp_K_0;
	}

	double calculateOffSetDefTemperature() const {
		if (redefTemperature) {
			return redefTemp - linearInterpolateTemperature(redefAltitude);
		}
		return 0;
	}

	bool isAtmosphereDefined() const {
		return transferTOAtoBOA != 0;
	}
	unsigned int numberOfAerosol() const {
		return (unsigned int) aerosols.size();
	}
	unsigned int minNumberOfDivisions() const {
		return aerosols.empty() ? 2u : aerosols[0].minimumNumberOfDivisions;
	}

	void loadFromParameters(const std::string & prefix) {
		transferTOAtoBOA = DartSAParameters::get<int>(prefix + ".transfer_TOAtoBOA");
		if (DartSAParameters::exists(prefix + ".indexTypeLink"))
			indexTypeLink = DartSAParameters::get<unsigned int>(prefix + ".indexTypeLink");

		if (transferTOAtoBOA == 1) {
			if (DartSAParameters::exists(prefix + ".AtmosphereBOAIA"))
				atmosphereBOAIAenabled = DartSAParameters::get<bool>(prefix + ".AtmosphereBOAIA.atmosphereBOAIAenabled");
			if (DartSAParameters::exists(prefix + ".ForwardScatteringFunction")) {
				gas_u = DartSAParameters::get<double>(prefix + ".ForwardScatteringFunction.gas_u");
				aerosols_u = DartSAParameters::get<double>(prefix + ".ForwardScatteringFunction.aerosols_u");
			}
		}
		if (transferTOAtoBOA != 2 && DartSAParameters::exists(prefix + ".TemperatureAtmosphere"))
			atmosphericApparentTemperature = DartSAParameters::get<double>(prefix + ".TemperatureAtmosphere.atmosphericApparentTemperature");

		if (transferTOAtoBOA != 0) {
			const std::string isAtmospherePrefix = prefix + ".IsAtmosphere";
			typeOfAtmosphere = DartSAParameters::get<int>(isAtmospherePrefix + ".typeOfAtmosphere");

			if (typeOfAtmosphere == 0) {
				const std::string propertyPrefix = isAtmospherePrefix + ".AtmosphericOpticalProperty";
				aerosolScaleFactor = DartSAParameters::get<double>(propertyPrefix + ".aerosolScaleFactor");
				aerosolOpticalDepth = DartSAParameters::get<double>(propertyPrefix + ".aerosolOpticalDepth");
				aerosolAlbedo = DartSAParameters::get<double>(propertyPrefix + ".aerosolAlbedo");
				g1 = DartSAParameters::get<double>(propertyPrefix + ".g1");
				g2 = DartSAParameters::get<double>(propertyPrefix + ".g2");
				a_HG = DartSAParameters::get<double>(propertyPrefix + ".a_HG");
				gasOpticalDepth = DartSAParameters::get<double>(propertyPrefix + ".gasOpticalDepth");
				gasScaleFactor = DartSAParameters::get<double>(propertyPrefix + ".gasScaleFactor");
				transmittanceOfGases = DartSAParameters::get<double>(propertyPrefix + ".transmittanceOfGases");
				hgG1 = g1;
				hgG2 = g2;
				hgA = a_HG;
				if (DartSAParameters::exists(propertyPrefix + ".courbureTerre"))
					courbureTerre = DartSAParameters::get<bool>(propertyPrefix + ".courbureTerre");
				if (DartSAParameters::exists(propertyPrefix + ".pointMilieu"))
					pointMilieu = DartSAParameters::get<bool>(propertyPrefix + ".pointMilieu");
				atmosphereTemperatureFileName = DartSAParameters::get<std::string>(isAtmospherePrefix + ".TemperatureFile.atmosphereTemperatureFileName");
			} else {
				const std::string modelPrefix = isAtmospherePrefix + ".AtmosphericOpticalPropertyModel";
				databaseName = DartSAParameters::get<std::string>(modelPrefix + ".databaseName");
				gasModelName = DartSAParameters::get<std::string>(modelPrefix + ".gasModelName");
				gasCumulativeModelName = DartSAParameters::get<std::string>(modelPrefix + ".gasCumulativeModelName");
				temperatureModelName = DartSAParameters::get<std::string>(modelPrefix + ".temperatureModelName");
				co2MixRate = DartSAParameters::get<double>(modelPrefix + ".co2MixRate");
				scaleOtherGases = DartSAParameters::get<bool>(modelPrefix + ".scaleOtherGases");
				if (scaleOtherGases) {
					const std::string gasesPrefix = modelPrefix + ".OtherGasesScale";
					coMulFactor = DartSAParameters::get<double>(gasesPrefix + ".coMulFactor");
					ch4MulFactor = DartSAParameters::get<double>(gasesPrefix + ".ch4MulFactor");
					n2oMulFactor = DartSAParameters::get<double>(gasesPrefix + ".n2oMulFactor");
					o2MulFactor = DartSAParameters::get<double>(gasesPrefix + ".o2MulFactor");
					n2MulFactor = DartSAParameters::get<double>(gasesPrefix + ".n2MulFactor");
					o3MulFactor = DartSAParameters::get<double>(gasesPrefix + ".o3MulFactor");
					nh3MulFactor = DartSAParameters::get<double>(gasesPrefix + ".nh3MulFactor");
					noMulFactor = DartSAParameters::get<double>(gasesPrefix + ".noMulFactor");
					no2MulFactor = DartSAParameters::get<double>(gasesPrefix + ".no2MulFactor");
					so2MulFactor = DartSAParameters::get<double>(gasesPrefix + ".so2MulFactor");
					hno3MulFactor = DartSAParameters::get<double>(gasesPrefix + ".hno3MulFactor");
					othersMulFactor = DartSAParameters::get<double>(gasesPrefix + ".othersMulFactor");
					scatMulFactor = DartSAParameters::get<double>(gasesPrefix + ".scatMulFactor");
				}
				precipitableWaterAmountCkeckbox = DartSAParameters::get<bool>(modelPrefix + ".precipitableWaterAmountCkeckbox");
				if (precipitableWaterAmountCkeckbox) {
					const std::string waterPrefix = modelPrefix + ".WaterAmount";
					defWaterAmount = DartSAParameters::get<int>(waterPrefix + ".defWaterAmount");
					switch (defWaterAmount) {
					case 0:
						mulFactorH2O = DartSAParameters::get<double>(waterPrefix + ".M_factor.mulFactorH2O");
						break;
					case 1:
						amountGPerCm2 = DartSAParameters::get<double>(waterPrefix + ".Amount_g_per_cm2.g_per_cm2");
						break;
					case 2:
						amountAtmCm = DartSAParameters::get<double>(waterPrefix + ".Amount_atm_cm.atm_cm");
						break;
					case 3:
						densityAtmCmPerKm = DartSAParameters::get<double>(waterPrefix + ".Density_atm_cm_per_km_altitude.atm_cm_per_km");
						waterAltitude = DartSAParameters::get<double>(waterPrefix + ".Density_atm_cm_per_km_altitude.altitude");
						break;
					case 4:
						relativeHumidity = DartSAParameters::get<double>(waterPrefix + ".Density_RH_temp_altitude.rh");
						waterTemperature = DartSAParameters::get<double>(waterPrefix + ".Density_RH_temp_altitude.temp");
						waterAltitude = DartSAParameters::get<double>(waterPrefix + ".Density_RH_temp_altitude.altitude");
						break;
					default:
						break;
					}
				}
				redefTemperature = DartSAParameters::get<bool>(modelPrefix + ".redefTemperature");
				if (redefTemperature) {
					redefTemp = DartSAParameters::get<double>(modelPrefix + ".TempParameters.temp");
					redefAltitude = DartSAParameters::get<double>(modelPrefix + ".TempParameters.altitude");
				}
			}

			int count = DartSAParameters::getNbOf(isAtmospherePrefix + ".Aerosol.AerosolProperties");
			for (int i = 0; i < count; ++i) {
				AtmosphereAerosol aerosol;
				aerosol.loadFromParameters(isAtmospherePrefix + ".Aerosol.AerosolProperties[" + std::to_string(i) + "]");
				aerosols.push_back(aerosol);
			}
		}

		if (transferTOAtoBOA == 2) {
			const std::string rtPrefix = prefix + ".AtmosphereRadiativeTransfer";
			atmosphericRadiativeTransfer = DartSAParameters::get<unsigned int>(rtPrefix + ".atmosphericRadiativeTransfer");
			if (DartSAParameters::exists(rtPrefix + ".TemperatureAtmosphere"))
				atmosphericApparentTemperature = DartSAParameters::get<double>(rtPrefix + ".TemperatureAtmosphere.atmosphericApparentTemperature");
			if (DartSAParameters::exists(rtPrefix + ".DirectionSetLink"))
				directionSetLink.loadFromParameters(rtPrefix + ".DirectionSetLink");
			hasImportedTransferFunctionsFile = DartSAParameters::exists(
					rtPrefix + ".AtmosphereIterations.AtmosphereTransfertFunctions.ImportedTransferFunctions.transferFunctionsFile");
			if (DartSAParameters::exists(rtPrefix + ".HybridAtmosphere"))
				isRadiativeTransfertInBottomAtmosphereDefined = DartSAParameters::get<bool>(
						rtPrefix + ".HybridAtmosphere.isRadiativeTransfertInBottomAtmosphereDefined");
			if (DartSAParameters::exists(rtPrefix + ".AtmosphereGeometry")) {
				const std::string geometryPrefix = rtPrefix + ".AtmosphereGeometry";
				heightOfSensor = DartSAParameters::get<double>(geometryPrefix + ".heightOfSensor");
				if (DartSAParameters::exists(geometryPrefix + ".MidAtmosphere")) {
					zAI = DartSAParameters::get<double>(geometryPrefix + ".MidAtmosphere.zAI");
					hCFAI = DartSAParameters::get<double>(geometryPrefix + ".MidAtmosphere.hCFAI");
				}
				if (DartSAParameters::exists(geometryPrefix + ".UpperAtmosphere")) {
					zHA = DartSAParameters::get<double>(geometryPrefix + ".UpperAtmosphere.zHA");
					hCFHA = DartSAParameters::get<double>(geometryPrefix + ".UpperAtmosphere.hCFHA");
				}
			}
		}
	}
};

}

#endif /* INCLUDE_INPUTS_STORAGE_ATMOSPHERE_HPP_ */
