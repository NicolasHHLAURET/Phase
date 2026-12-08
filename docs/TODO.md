# Known TODOs / open points (next sessions)

- PHASE 2b-2d OF AtmosphereParameters REMOVAL (items 52-53): migrate, as
  file-level units (leaves cannot move without their callers): PhaseProperty.hpp
  + AtmosphereComposition.hpp (findWaterColumn, treatWater,
  readAndProcessGroundH2Oparameters, computeSpectralTransmittance{,PerThread,PerBand},
  computeMPrimeGasAndAerosolsForAnalyticalTemperature -- fix its by-value
  boost::thread arg to cref, save/readHenyeyGreensteinParameters,
  readAndWriteOzone, readAndWriteTemperature, getNumberOfValuesInAllTable-area,
  initializeAerosolPropertyVector), then the Phase.cpp callees
  (executeAtmosphereWithDatabase, executeAtmosphereNcWithoutDatabase,
  writeAtmosphereNcWithDatabase); finally delete legacyAtmosphereParameters,
  mapLegacyAtmosphereParameters, setDefaultAtmosphereParameters and the
  AtmosphereParameters struct (PhaseStructure.hpp).
- PHASE 2 OF AtmosphereParameters REMOVAL (item 52): switch the atmosphere
  callees (PhaseProperty::getIdsInAtmosphericTablesFromGasTable,
  executeAtmosphereWithDatabase, executeAtmosphereNcWithoutDatabase,
  writeAtmosphereNcWithDatabase) and the ~15 PhaseProperty functions taking
  AtmosphereParameters (findWaterColumn, treatWater, computeSpectralTransmittance,
  computeMPrimeGasAndAerosolsForAnalyticalTemperature, save/readHenyeyGreensteinParameters,
  readAndProcessGroundH2Oparameters, readAndWriteOzone, readAndWriteTemperature,
  readAndWriteAtmosphereComponentAsNcdfGroup, AtmosphereComposition.hpp:116, ...)
  to phsdata::Atmosphere (which now has the runtime/derived section), then delete
  mapLegacyAtmosphereParameters, setDefaultAtmosphereParameters and the struct.
- V6 ATMOSPHERE/SOURCES READERS (items 50-51): only genDTO.sceneAltitude still
  uses temporary staging in PhaseGeneralParametersDTO -- move it into a proper
  phsdata scene-geometry structure when the sceneGeometry.xml reader is written;
  fullyPrecomputed is evaluated in processingAtmosphere meanwhile.
  minimumNumberOfDivisions is now per-aerosol in v6 (AerosolProperties) but
  AtmosphereParameters keeps a single value (first aerosol's) -- decide the
  proper semantics. phsdata::Atmosphere does not yet read the v6-only subtrees:
  IgnoredGas/FillH2O, AtmosphereComponents, AtmosphereExpertModeZone,
  HybridAtmosphere CellDimensions, IsRadiativeTransfertInBottomAtmosphere,
  HybridAtmosphereBRFMap, MonteCarloAtmosphere/AtmosphereBackgroundProperties,
  gasGroup/correctionBandModel/ignoreGasForExtrapolation.

- EQUIVALENT-LAMBERTIAN FROM VEGETATION: DONE (this session). treatFoliar now
  builds front/back PropertyLambertian vectors and calls the public
  LambertianMaterialWriter::writeLuxCoreMaterial(genDTO, materialIndex,
  materialID, properties, fluorescenceResults) core (the LambertianMulti
  overload delegates to it + adds nodeMultiplicativeFactor handling). This
  fixes the emissivity padding (extra Q,U,V / PSI,PSII bands now zero-padded
  via appendPerBandZeroPadded) and adds the bioClimaticFilePath key for
  fluorescent materials. Thermal/temperature keys dropped (EmissionMaterial).
  Foliar optical factors ("v<model>OF") still written in treatFoliar.
  NOTE for owner: "fluorescencefiles" now comes from
  FluorescenceResults.fileName (includes ".txt"; the old foliar block wrote
  "fluorescence_5_<model>_<face>" WITHOUT the extension) and the material
  "id" key is now written (old block had none) with the equivalent index.
  PhaseDAO::readTemperatureProperties stays dropped (never implemented).
- FOLIAR PROSPECT GENERATION: DONE (see history item 11). prepareProspect()
  covers surface lambertians AND vegetation (top/bottom faces) from the
  phsdata structs; no more PhaseDAO reads or static maps on this path.
- PER-MODEL DIRECTION SETS: DONE (see history item 13). VegetationMaterialWriter
  loops the UnderstoryMulti models grouped by DirectionSetLink and redoes the
  direction-set-dependent precomputing only on change; output model index is
  UnderstoryMulti::indexFunction.
- Port the remaining foliar PhaseDAO reads into phsdata::UnderstoryMulti:
  readCoeffDiffParametersForFoliar (LAD params) DONE (item 19);
  readCoeffDiffParametersForFoliarOpticalFactors DONE (item 20);
  readMultiplicativeFactorFoliar DONE (item 22).
- Remove the redundant per-band LAD recompute inside
  PhasePolarization::computeAndWriteFoliarPolarizationMatrix{,NotBinary}:
  DONE (history item 18).
- Rename the identifier useBioCLimaticProfileEta -> useBioClimaticProfileEta
  (lowercase l): DONE (history item 15).
- NetCDF/HDF5 atmosphere path: build netcdf-c + netcdf-cxx4 + hdf5 into the
  prefix and flip DART_WITH_NETCDF to finish gating work.
- CRLF normalization (7 files).
- Boost→std migration plan (agreed): shared_ptr/optional/lexical_cast/
  algorithm-string → std; regex→std::regex; filesystem→std::filesystem;
  thread→std::thread; date_time→std::chrono; uuid stays (header-only) for now.
- Old-style leftovers in Phase.cpp (3700 lines, ex-Phase.c): magic numbers
  TYPE_MODELISATION_* defines, French/English mix, commented-out log4cplus.
- librairieDart files NOT in dart_core yet (libIlwis, MakInversionParser,
  netcdf, yaml, lut/inversion databases, JobWriter): add when a module
  needs them. MakInversionParser still uses TinyXML (needs port to pugixml).
- FOLIAR C-STRUCTURE CLEANUP: DONE (item 23). Single-slot per-model storage
  in FoliarModel/FoliarComputation; per-model data computed in treat() only.
  (Reference note: the single-slot LAD vectors were item 16, commit a45629a;
  item 17 is the patch-transfer incident of that delivery.) Possible later
  iterations: equivalentFront/BackLambertian live in the slot although they
  are only used within treat() -- could become writer locals.
- REFACTOR INTO MaterialWriter CLASSES (same pattern as the Lambertian / Hapke
  / RPV writers): ALL DONE -- treatSpecular (item 29), treatMixedMaterial
  (item 31, MixedMaterialWriter), treatPhaseExtern (item 33,
  DiscreteBSDFMaterialWriter).
- DEAD CODE REMOVAL: DONE for Phase.cpp (item 36), PhaseDAO.cpp (item 37),
  PhaseSurfaces.cpp (item 38, file deleted by owner as 3b5d00c; the file's
  whole treatHapke tree + computeSpecular + the Lambertian-OF DAO reader
  removed in the completing commit), PhaseVegetation.cpp (deleted by owner
  in 9ce2d65), PhaseProperty (item 39: _multiplicativeFactorFor* vectors,
  _reflectanceModelsParameters, 93 dead methods; item 40:
  computeSpecularAlbedo + the 4 model-count statics and their accessors).
  REMAINING: sweep the other Phase/src files (PhaseThermal.cpp, foliar/,
  materials/).
- WRITEFOLIAR OUTPUT KEYS: none of the keys written by
  FoliarComputation::writeFoliar() are read by any consumer anymore (owner,
  2026-11-30) -- verify against the LuxCore consumer, then remove in a later
  pass.
- PhaseDAO Coeff_diff CALL SITES: ALL GONE (items 41-43, fluid path steps
  1-3). phsdata AirFunction storage in genDTO._volumesMaterials.
  airMultiFunctions; fluids written by phase::FluidMaterialWriter (treatFluid
  moved out of Phase.cpp) using the shared OpticalFactorsTextureWriter for the
  f<i>OF texture; no more AirPhaseFunction vector (item 46). PhaseDAO has zero
  Coeff_diff.* readers left. Step 4 remains: uniformise FluidMaterialWriter
  with the other MaterialWriters; NOTE owner 2026-12-02: v6 drops
  duplicateFirstMatrixLayer -- 2D-vs-3D now via VoxelNumber, no more
  inputsDuplication key in the custom LuxCore -- and the Fluo/Polarization
  padding present in old treatFluid's OF texture is not reproduced by
  OpticalFactorsTextureWriter (same gap as all writers): sort out at step 4.
  The Hapke/Specular Lambertian-OF call site is gone with PhaseSurfaces.cpp
  (item 38); the v6 templates give Hapke its own OF subtree, and the v6
  writers (OpticalFactorsTextureWriter, h1981<i>OF / lambertian textures)
  replace that old buggy call.
- INDEX VALIDATION: DONE (item 49). PhaseDAO::validateMaterialIndices runs after
  parseOpticalMaterials and reassigns invalid (XML -1 -> UINT_MAX) or duplicated
  indexFunction values per material group (surface type / understory / air) to the
  smallest unused index, with a cerr warning. The equivalent-lambertian and BOA
  counters are seeded above the max real index (nextFreeIndexOfType /
  nextFreeAirIndex), so sparse unique indices cannot collide.
- PHASEPROPERTY GLOBAL STATICS CLEANUP (end of v6 modernization): counts and
  flags still read from PhaseProperty statics must come from the phsdata
  DTOs (genDTO._surfaceMaterials etc.) instead. DONE for the model counts
  (item 40): the 4 counters and their accessors are deleted; counts come from
  genDTO (SurfacesMaterials::countOfType / understoryMultiFunctions) and the
  equivalent-lambertian counter lives in VegetationMaterialWriter. REMAINING
  (out of scope until end of modernization): the other statics
  (_numberOfSpectralBands, _solarIrradianceValues, flags, ...).
- v6.1: addPhaseExternToDatabase / AddPhaseExtern (populate the .db from a
  text file) is currently done by an external program; doing it inside Phase
  is future work (deferred, not needed for the v6/C++17 modernization).
- DATABASE SELF-DESTRUCT: DONE (item 35). The destruction of temporary
  (prospect/marmit uuid) databases moved into the classes that create them:
  new PhaseUtils::destroySelfDestructDatabases(opticalProperty) (bottom DB
  first, water types never touched), called at the end of every surface
  MaterialWriter::treat() (also on the prepareDatabase-failure path) and at
  the end of VegetationMaterialWriter::treat() per understory model. The old
  end-of-execute_batchPhase selfDestruct loop and createDatabasesReadingProperties
  (which rebuilt only a partial list, so surface-lambertian temp DBs leaked)
  are deleted. Verified: DB files are read exactly once, inside the owning
  writer (readReflectanceParameters call sites), and never re-opened after;
  temp DB names are per-material uuids (multithreading-safe); shared/user DBs
  (Lambertian_mineral.db, getDatabasePath DBs, water) are never flagged. The
  wholesale temp-dir wipe at the end of executePhase (Phase.cpp ~349) is kept
  as a safety net. Marmit-failure partial uuid DB is removed in
  LambertianMaterialWriter::prepareDatabase. DiscreteBSDF's .phaseExternData.bin
  is a simulation OUTPUT (referenced by LuxCore keys), not a temp DB.
- FOLIAR OPTICAL FACTORS Top-vs-Bottom: the v5/v6 XMLs define optical
  factors for BOTH UnderstoryMultiTopModel and UnderstoryMultiBottomModel.
  The standard v<i>OF section currently uses Top only, and the
  equivalent-lambertian materials reuse the SAME foliar texture for
  consistency (item 20). Open question: what are the Bottom OFs for?
  Compare with PhaseOld/ and the templates; decide whether bottom-face
  outputs must use the Bottom list.
- AIRPHASEFUNCTION OWN DB LOADING (owner question, non-critical, after full v6
  upgrade): why does AirPhaseFunction use its own database loading
  (AirPhaseFunctionFileLoader + the DartEnv::getDatabasePath quirk in
  readFileData) instead of the shared database path used by the other materials?
- AIRPHASEFUNCTION OWN INTERPOLATION (owner question, non-critical, after full v6
  upgrade): why does AirPhaseFunction have its own computeTrapezeInterpolation
  instead of the shared interpolation used by the rest of the code?
- PhaseOld/ (added in 9dc5a2f) = code of Phase before the factorization, kept
  for old-vs-new comparison and validation (bugs, unintended behavior
  changes, new behaviors to document).
- MODULE PROGRESS REPORT: setParametersForPrintingProgress() was DELETED in
  item 39 (it was uncalled and read _reflectanceModelsParameters; owner wants
  it rewritten from scratch). checkProgress() + _tInit/_tMiddle/_tModulo/
  _tToPercent/_tIteration remain in PhaseProperty and are LIVE: checkProgress()
  is called from readReflectanceParametersPerThread (PhaseProperty.hpp), which
  readReflectanceParameters spawns per thread and which all 7 material
  writers call; setTimeInit is called in Phase.cpp; _tModulo defaults to 1
  (item 28, so no division by zero). (An earlier note called them UNCALLED --
  wrong, corrected in item 40.) Rewrite the progress report properly LATER,
  after all the processes themselves are completed.
- BOA AEROSOLS INDICE KEY (weirdness noted by owner 2026-12-03, item 44):
  processingAtmosphere writes pkmg.cleFonctionPhaseAirAerosolsIndice() once
  PER aerosol with an increasing index -- the same key is appended multiple
  times with different values in outCoeffSpecProperties. Check whether the
  consumer expects a single (last?) value or a list, and whether the molecule
  key should be written only when airInEarthSceneDefinedForRadiativeTransfer.
- PKMG/OUTCOEFFSPECPROPERTIES GENERAL CHECK-UP (owner 2026-12-03, item 44):
  most data now goes to the LuxCore SCN files; audit all remaining
  pkmg/outCoeffSpecProperties uses to see what remains useful, what is
  redundant, and what consumers (incl. LuxCore) still read. Linked to the
  WRITEFOLIAR OUTPUT KEYS task. FluidMaterialWriter::processAll now takes only
  genDTO (item 46).

