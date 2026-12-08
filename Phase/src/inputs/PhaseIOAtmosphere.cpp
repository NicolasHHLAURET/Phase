/*
 * PhaseIOAtmosphere.cpp
 *
 *  v6 reader for atmosphere.xml (root node Atmosphere).
 */
#include "PhaseDAO.hpp"

void PhaseDAO::parseAtmosphere(PhaseGeneralParametersDTO & genDTO) {
	if (DartSAParameters::exists("Atmosphere"))
		genDTO._atmosphere.loadFromParameters("Atmosphere");
	// Scene altitude (v6: sceneGeometry.xml LatLon; v5 fallback: maket.xml)
	if (DartSAParameters::exists("SceneGeometry.LatLon.altitude")) {
		genDTO._atmosphere.sceneAltitude = DartSAParameters::get<double>("SceneGeometry.LatLon.altitude");
	} else if (DartSAParameters::exists("Maket.LatLon.altitude")) {
		genDTO._atmosphere.sceneAltitude = DartSAParameters::get<double>("Maket.LatLon.altitude");
	}
}

void PhaseDAO::mapLegacyAtmosphereParameters(const PhaseGeneralParametersDTO & genDTO, AtmosphereParameters& atmosphereParameters) {
		const phsdata::Atmosphere & atm = genDTO._atmosphere;

		atmosphereParameters.computationMethodTOAtoBOA = atm.transferTOAtoBOA;
		if (atmosphereParameters.computationMethodTOAtoBOA == 0) {
			atmosphereParameters.isAtmosphereDefined = 0;
		} else {
			atmosphereParameters.isAtmosphereDefined = 1;
		}
		atmosphereParameters.gas_u = atm.gas_u;
		atmosphereParameters.aerosols_u = atm.aerosols_u;
		atmosphereParameters.sceneAltitude = atm.sceneAltitude;
		atmosphereParameters.airInEarthSceneDefinedForRadiativeTransfer = atm.isRadiativeTransfertInBottomAtmosphereDefined ? 1 : 0;
		atmosphereParameters._directionSetIndex = atm.directionSetLink.indexDirectionSetLink;

		if (atmosphereParameters.isAtmosphereDefined == 1 || atmosphereParameters.airInEarthSceneDefinedForRadiativeTransfer == 1) {

			atmosphereParameters.isAtmosphereDatabase = atm.typeOfAtmosphere;

			if (atmosphereParameters.isAtmosphereDatabase == 1) {

				atmosphereParameters.databaseName = atm.databaseName;
				atmosphereParameters.co2MixRate = atm.co2MixRate;
				atmosphereParameters.ifDefAmountOtherGases = atm.scaleOtherGases;
				if (atmosphereParameters.ifDefAmountOtherGases) {
					atmosphereParameters.coMulFactor = atm.coMulFactor;
					atmosphereParameters.ch4MulFactor = atm.ch4MulFactor;
					atmosphereParameters.n2oMulFactor = atm.n2oMulFactor;
					atmosphereParameters.o2MulFactor = atm.o2MulFactor;
					atmosphereParameters.n2MulFactor = atm.n2MulFactor;
					atmosphereParameters.o3MulFactor = atm.o3MulFactor;
					atmosphereParameters.nh3MulFactor = atm.nh3MulFactor;
					atmosphereParameters.noMulFactor = atm.noMulFactor;
					atmosphereParameters.no2MulFactor = atm.no2MulFactor;
					atmosphereParameters.so2MulFactor = atm.so2MulFactor;
					atmosphereParameters.hno3MulFactor = atm.hno3MulFactor;
					atmosphereParameters.othersMulFactor = atm.othersMulFactor;
					atmosphereParameters.mulScatMulFactor = atm.scatMulFactor;
				}
				atmosphereParameters.numberOfAerosol = (int) atm.aerosols.size();
				for (const phsdata::AtmosphereAerosol & aerosol : atm.aerosols) {
					atmosphereParameters.aerosolsModelName.push_back(aerosol.aerosolsModelName);
					atmosphereParameters.aerosolCumulativeModelName.push_back(aerosol.aerosolCumulativeModelName);
					atmosphereParameters.hgParametersModelName.push_back(aerosol.hgParametersModelName);
					atmosphereParameters.aerosolOpticalDepthFactor.push_back(aerosol.aerosolOptDepthFactor);
				}

				atmosphereParameters.gasModelName = atm.gasModelName;
				atmosphereParameters.gasCumulativeModelName = atm.gasCumulativeModelName;
				atmosphereParameters.temperatureModelName = atm.temperatureModelName;
				atmosphereParameters.h2oAmountCkeckbox = atm.precipitableWaterAmountCkeckbox;
				atmosphereParameters.redefTemperature = atm.redefTemperature;
				if (atmosphereParameters.redefTemperature) {
					atmosphereParameters.redef_temp = atm.redefTemp;
					atmosphereParameters.redef_altitude = atm.redefAltitude;
				}

				if (atmosphereParameters.h2oAmountCkeckbox) {
					atmosphereParameters.h2oAmountDef = atm.defWaterAmount;
					switch (atmosphereParameters.h2oAmountDef) {
					case 0:
						atmosphereParameters.mulFactorH2O = atm.mulFactorH2O;
						break;
					case 1:
						atmosphereParameters.def_amount_H2O_g_per_cm2 = atm.amountGPerCm2;
						break;
					case 2:
						atmosphereParameters.def_amount_H2O_atm_cm = atm.amountAtmCm;
						break;
					case 3:
						atmosphereParameters.def_density_atm_cm_per_km = atm.densityAtmCmPerKm;
						atmosphereParameters.def_altitude = atm.waterAltitude;
						break;
					case 4:
						atmosphereParameters.def_rh = atm.relativeHumidity;
						atmosphereParameters.def_temp = atm.waterTemperature;
						atmosphereParameters.def_altitude = atm.waterAltitude;
						break;
					default:
						cerr << "Option is not implemented" << endl;
						abort();
					}
				}
			} else {
				atmosphereParameters.aerosolScaleFactor = atm.aerosolScaleFactor;
				atmosphereParameters.aerosolOpticalDepthForScattering = atm.aerosolOpticalDepth;
				atmosphereParameters.aerosolSingleScatteringAlbedo = atm.aerosolAlbedo;
				atmosphereParameters.henleyGreensteinParameters.resize(1);
				atmosphereParameters.henleyGreensteinParameters[0].g1 = atm.g1;
				atmosphereParameters.henleyGreensteinParameters[0].g2 = atm.g2;
				atmosphereParameters.henleyGreensteinParameters[0].a = atm.a_HG;
				atmosphereParameters.gasOpticalDepthForScattering = atm.gasOpticalDepth;
				atmosphereParameters.gasScaleFactor = atm.gasScaleFactor;
				atmosphereParameters.gasTotalTransmittanceForAbsoption = atm.transmittanceOfGases;
				atmosphereParameters.atmosphereTemperatureFileName = atm.atmosphereTemperatureFileName;
			}
			if (atmosphereParameters.isAtmosphereDefined) {
				atmosphereParameters.sensorHeight = atm.heightOfSensor;
				if (!atm.aerosols.empty())
					atmosphereParameters.minimumNumberOfDivisions = atm.aerosols[0].minimumNumberOfDivisions;
			}

		} else {
			cout << "   -> No atmosphere simulation" << endl;
		}
}

