# History of the rework (what was done, in order)

1. Modern top-level CMakeLists.txt (C++17, find_package, incremental module
   inclusion: modules without CMakeLists.txt are skipped with a message).
   Per-library CMakeLists for libDartBase/Geometry/Env/Document, librairieDart
   (dart_core subset), Phase.
2. Removed all dynamic exception specifications (throw(...)) — illegal in C++17.
   Removed the unused `#define byte uint8_t` (GeneralDef.hpp).
3. DartXML ported from TinyXML/TinyXPath to pugixml (TinyXPath unreachable;
   only S_xpath_string/o_xpath_string were used). Unused XPath accessors
   dropped. Fixed pre-existing bug: DartXML::set() passed newKey instead of
   key to formatKey().
4. CRLF files remaining (7, e.g. DartException family, MakInversionParser):
   empty `throw()` specs left in place (legal, deprecated). Normalizing
   CRLF→LF is a wanted later cleanup.
5. Phase: YAML path stripped (PhaseDAO _useYaML/getInputsDAO, YaMLContainer
   files deleted, "yaml" CLI option removed). Dead relative SOCI includes
   replaced by <soci/soci.h> / <soci/sqlite3/soci-sqlite3.h>.
6. Foliar fluorescence: the free functions computeFluorescenceMatrices /
   writeFluorescenceToSimulationProperties were declared+called but NEVER
   defined (in any commit). Ported to the new phase::FluorescenceService via
   computeFoliarFluorescenceMatrices() in Phase.cpp — a bridge converting the
   legacy FluorescenceParameters struct into phsdata::ProspectExternParameters /
   FluorescenceExternParameters. OWNER: please review the field mapping
   (chlorophyll→cab, structureCoeff→n, useNewCm→useCm, ...).
7. phsdata storage fixes: legacy EmissionMaterials::VoxelNumber renamed
   EmissionVoxelNumber (clashed with new phsdata::VoxelNumber);
   MultiplicativeFactorList::loadFromParameters made virtual (override);
   FoliarComputation::_numberOfAngularSectors member added;
   CSVReader::getDouble gained its missing key parameter;
   never-defined computePhaseFunctionForAngularSector call removed.
8. Direction sets: new phsdata::UnderstoryMulti storage (vegetation) with
   DirectionSetLink (unsigned int indexDirectionSetLink), new
   phsdata::VolumesMaterials container, parsed from Materials.Volumes in
   PhaseDAO::parseOpticalMaterials, stored in genDTO._volumesMaterials.
9. processVegetationVolumeMaterials (PhaseVegetation.cpp) completed: returns
   VegetationVolumeMaterials (unique_ptrs to FoliarModel/FoliarComputation/
   LADComputation — they are non-copyable, hold references — plus fTFoliar,
   point lists, per-band sun-irradiance flags). Caller writes:
   writePhasePropertiesSpectralIrradiance(outCoeffSpecProperties, pkmg, genDTO).
   Direction set resolved by getVegetationDirectionSetIndex(): first valid
   UnderstoryMulti link drives the SHARED precomputing. TRUE per-model
   direction sets still need per-model support in FoliarModel/FoliarComputation.
   testIfUseSun RESOLVED in item 26: the "spectralDomain != Thermal" variant
   below was authored at 30ea479 on the broken initial commit cfa3288
   (dangling call in src/PhaseVegetation.cpp:35, no definition in the tree);
   the PhaseOld rule minus the LiDAR term was restored instead (OWNER
   confirmed).
10. misc: Hapke2012/RPV writer constructors defined; header-defined functions
    marked inline (DartXML::getStringWithPossibleWhiteSpace, luxcore helpers,
    CSVReader::split) — multiple-definition link errors otherwise;
    libDependencies/memory_tools.hpp (missing lib) replaced by self-contained
    getTotalSystemMemory/getAvailableSystemMemory (sysconf/_WIN32);
    extern "C" int sqlite3_initialize(void); declaration only — SOCI declares
    a global VARIABLE named sqlite3 which clashes with the sqlite3 TYPE if
    sqlite3.h is included after soci headers;
    atmospherePhaseFunction/computeAndWritePolarizationMatrixAtmosphere call
    sites updated to new sunDirection signatures; processSurfaceMaterials and
    OpticalFactorsTextureWriter take non-const genDTO (they write LuxCore keys);
    self-destruct database list rebuilt via createDatabasesReadingProperties.
11. Foliar prospect generation ported to the phsdata storage (was the open TODO):
    ProspectExternParameters/ProspectExternalModule/FluorescenceExternParameters
    moved from lambertian/Lambertian.hpp to the shared
    opticalMaterials/ProspectExternalModule.hpp; new phsdata::UnderstoryModel
    (modelName, databaseName, prospectExternalModule) and extended
    phsdata::UnderstoryMulti (hasDifferentModelForBottom, functionName,
    indexFunction, UnderstoryMultiModel/Top/Bottom optional nodes,
    getTopModel()/getBottomModel()); prepareProspect() now iterates
    genDTO._volumesMaterials.understoryMultiFunctions and stores the generated
    uuid database name in each face's databaseName (trigger mirrors Lambertian:
    useProspectExternalModule || isFluorescent, externParameters required);
    createDatabasesReadingProperties() takes genDTO and builds the foliar
    entries from the struct (specular foliar data dropped -- old XML handled by
    the external upgrader); static mapPrepareProspectFoliarTop/Bottom and the
    dead PhaseDAO readers (readCoeffDiffParametersForIsProspectUseFoliar,
    readCoeffDiffParametersForFoliarDatabases(XML),
    readCoeffDiffParametersForProspect(XML)) removed;
    processVegetationVolumeMaterials takes numberOfFoliarModels from
    genDTO._volumesMaterials.
12. Patch-transfer repair validated on the foliar patch (this session):
    the plain-text patch arrived with 2 whitespace-only lines DELETED
    (structural "corrupt patch at line 457") plus tab mangling on
    context/removed lines; after reinserting the 2 dropped lines and
    `git am --ignore-whitespace`, the post-am tree hash matched exactly
    (0a98de5222a12372f4f27e22b73f753bdc5f9a9b on top of ce3c619; receiver
    evidence in transfer/failed/, applied in commit 965fa10). See new
    pitfall (d) and protocol point 5.
13. Per-model direction sets + treatFoliar rewrite (this session): new
    phase::VegetationMaterialWriter (Phase/materials/) ports the old treatFoliar
    body to the phsdata structs; models are iterated grouped by DirectionSetLink
    (stable order within a group, output model index = UnderstoryMulti::
    indexFunction) and prepareVegetationDirectionSet() (PhaseVegetation.cpp)
    redoes the direction-set-dependent precomputing (init + computeLadData +
    readMultiplicativeFactor + computeFoliarCosinePsi + foliarPrecomputing)
    only when the direction set changes. processVegetationVolumeMaterials() now
    only allocates the shared FoliarModel/FoliarComputation/LADComputation and
    computes useSpectralIrradianceForReflectance. The sphereMap line lost during
    the earlier extraction is restored as a writer member, built once from
    fTFoliar.iterationStepPhi (SphereDiscretizationMap(1.0, deltaPhi) does not
    depend on the direction set). buildFoliarOpticalPropertyParameters()
    (PhaseVegetation.cpp) is shared by createDatabasesReadingProperties() and
    the writer. Old treatFoliar, computeFoliarFluorescenceMatrices,
    computeFoliarSpecular and the commented treat* loop in Phase.cpp removed.
    Foliar specular database dropped (external XML upgrader handles old inputs).
    Bug fix: LambertianMaterialWriter::prepareDatabase() now uses
    DartEnv::getOutputTempDatabasePath(true) + selfDestruct for prospect-
    generated databases (it wrongly used getDatabasePath -> wrong folder).
14. Vegetation-writer patch delivery (same session, owner-applied as
    015c6e8; post-am tree vs 37a77a6 =
    5f7c0e047d2b798e75c0b8ae9954f5314463cbf7, `git diff -w` vs the sender's
    commit b35bea3 empty -- the owner accepted the 32 whitespace-only-damaged
    added lines, cosmetic rework planned): the repair loop ran a second time
    with NEW structural corruption modes (pitfalls (e)/(f)): a split context
    line, a dropped "-" line, a junk char on an @@ header, a marker flip
    " " -> "-", backslash insertions before quotes in removed lines, and
    sender-side CASE FLIPS inside the transmitted repair script (8x
    useBioClimaticProfileEta instead of the code's useBioCLimaticProfileEta)
    which passed `git apply --check` but failed `git am` at Phase.cpp:1514.
    The corrected repair script was then sent base64-encoded with the
    decoded-script sha256 as the gate, and the patch applied with
    `git am --ignore-whitespace`.
15. BioClimatic typo fix (owner decision, after the vegetation-writer
    patch): the identifier useBioCLimaticProfileEta (capital L) renamed to
    useBioClimaticProfileEta in all 6 code files -- 16 occurrences including
    the generated scene-property key strings ("useBioCLimaticProfileEta" and
    the "topUse..."/"bottomUse..." variants in the material writers); no XML
    input references these keys. Note: pitfall (f) and item 14 above still
    quote the pre-rename spelling (historical incident description).
16. Per-model LAD (this session): the LAD and g-function vectors of FoliarModel
    collapsed from [nbModels][...] to single slots, and LADComputation is now
    stateless per model (only a scratch PDF buffer; the unused
    _transmTransfertFunctionVector member reference dropped). computeLadData
    (which looped over ALL models at direction-set preparation) is replaced by
    computeLadDataForModel(), called from VegetationMaterialWriter::treat() for
    the model being treated only. Index-confusion fix: PhasePolarization and
    computeAndWriteAverageBioClimaticProfile now use the model POSITION
    (foliarIndice) for all FoliarModel/LAD data access; the XML indexFunction
    (getModelIndex()) is used only for output naming. LADComputation methods
    lost their modelIndex parameter (writeLad keeps one, for the output file
    name only).
17. Per-model LAD patch delivery (same session): owner-applied as a45629a,
    tree 549048aa5bce3f61089ec33cb93db22a896594bc instead of the sender's
    2293cda4... -- classified BENIGN: 1047/1047 lines arrived (no structural
    damage), 353 lines with leading-indentation damage only (315 tab->space,
    38 tabs dropped), `git diff -w` vs the sender's commit empty. New
    pitfall variant noted in (a); failed transfer files now live in the
    dedicated AICommunications repo (protocol 3/5, checklist 4).
18. PhasePolarization LAD recompute removed (this session): both
    computeAndWriteFoliarPolarizationMatrix{,NotBinary} no longer re-read the
    LAD parameters nor recompute the LAD per spectral band -- the LAD of the
    model being treated is computed once by computeLadDataForModel() in
    VegetationMaterialWriter::treat(). The foliarIndice and ladComputation
    parameters (and the LADComputation include) were dropped from both
    functions; behavior unchanged (same model, same parameters, single-slot
    LAD vectors).
19. Foliar LAD params ported to phsdata (this session, templates in
    Phase/inputTest/XMLTemplate v5+v6 used as the exhaustive reference):
    phsdata::UnderstoryMulti now loads lad, dimFoliar, thermalHotSpotFactor,
    DirectionalClumpingIndexProperties (clumpinga/clumpingb/omegaMin/omegaMax)
    and the conditional LAD children (Ellipsoidal.ala, Elliptical.thetam/
    epsilon, BoundedUniform.nbAla/nthAla, UserDefined.fileName,
    Manual.lad_m/lad_b0/lad_b1/lad_b2) via exists() guards.
    computeLadDataForModel() now takes the UnderstoryMulti and copies these
    into the per-model FoliarModel params (no PhaseDAO read); the DAO functions
    readCoeffDiffParametersForFoliar{,XML} are deleted. v5->v6 renames handled
    by the external XML upgrader, not here.
20. Foliar optical factors ported to phsdata + written by Phase itself (this
    session): new phsdata::UnderstoryMultiplicativeFactor{,List} (mirrors the
    lambertian ones, with leafTransmittanceFactor), loaded in
    UnderstoryModel as nodeMultiplicativeFactor from
    UnderstoryNodeMultiplicativeFactorForLUT. VegetationMaterialWriter::treat()
    now writes the v<foliarIndice>OF texture via
    OpticalFactorsTextureWriter::writeTexture() (like the surface writers;
    previously written by another module) and the equivalent-lambertian
    materials reference the SAME foliar texture -- fixing the bug where the
    old code read the LAMBERTIAN optical factors with the foliar model index.
    PhaseDAO::readCoeffDiffParametersForFoliarOpticalFactors deleted.
    NOTE: duplicateFirstMatrixLayer in the v6 template is a producer-side
    error (to be dropped from the XML); phsdata deliberately does NOT read it.
21. TODO section consolidated (this session, agreed with owner): added the
    open points below (Foliar C-structure cleanup, treatSpecular/
    treatPhaseExtern/treatMixedMaterial refactorization, treatHapke dead code,
    remaining PhaseDAO call sites, database self-destruct, foliar OF
    Top-vs-Bottom). PhaseOld/ (added in 9dc5a2f) holds the pre-factorization
    code for old-vs-new comparison and validation.
22. Foliar multiplicative factors ported to phsdata (this session): the last
    foliar PhaseDAO read is gone. phsdata::VolumesMaterials now loads
    integrationStepOnTheta/Phi (defaults 1/10, like the old DAO) and snaps
    them to the divisor tables via snapToNearestDivider -- verified
    equivalent to the old DAO snapping for all integer values -5..500.
    phsdata::UnderstoryModel loads the useMultiplicativeFactorForLUT flag.
    The v5-only diffuseTransmittanceAcceleration attribute is no longer read
    (dropped in the v6 template): the FoliarModel acceleration factors stay
    at the initFoliarModel default 0, and will disappear with the FoliarModel
    C-structure cleanup. New fillFoliarModelMultiplicativeFactors()
    (PhaseVegetation.cpp) fills the per-model FoliarModel adaxial/abaxial
    reflectance and leaf transmittance from each UnderstoryMulti's top/bottom
    nodeMultiplicativeFactor, iterating the per-band factors one-to-one with
    the spectral bands (producer guarantee documented in
    MultiplicativeFactor.hpp; same convention as the lambertian writer).
    readMultiplicativeFactor() (Phase.cpp) lost its foliar call and its
    step/foliarModel out-params; prepareVegetationDirectionSet() takes the
    snapped steps from genDTO._volumesMaterials. PhaseDAO::
    readMultiplicativeFactorFoliar{,XML} and
    readFoliarMultiplicativeFactorForModelXML are deleted. BEHAVIOR FIX
    (agreed with owner): the old readFoliarMultiplicativeFactorForModelXML
    shadowed its modelKey parameter with a local, so with
    hasDifferentModelForBottom=1 the bottom face was filled from the TOP
    model's node; the port reads the actual Bottom model
    (UnderstoryMultiBottomModel) for the abaxial side, falling back to the
    top model when hasDifferentModelForBottom=0. v6 node/attr names:
    UnderstoryNodeMultiplicativeFactorForLUT /
    UnderstoryMultiplicativeFactorForLUT / leafTransmittanceFactor.
23. Foliar C-structure cleanup (this session): FoliarModel now stores ONE
    FoliarModelParameters slot for the current model (the LAD/g-function
    vectors were already single-slot since item 16); all setters/getters lost
    their model-index parameter. Per-model data is computed only when the
    model is treated: computeLadDataForModel() and the new per-model
    fillFoliarModelMultiplicativeFactors(understory, foliarModel) are both
    called from VegetationMaterialWriter::treat() (the fill moved out of
    prepareVegetationDirectionSet, which no longer loops the models).
    FoliarComputation's _preDiffuseTransfertFunctionVector lost its
    [modelIndex] level (single slot [4][dir][dir]) and now references the
    single FoliarModelParameters slot. This removes the last
    indexFunction-vs-position mixup: computeFoliarPerBand used to read
    _parametersForFoliarModels[foliarPropertyParameters.getModelIndex()]
    (= XML indexFunction) while the setters wrote at the loop position --
    latent out-of-bounds when indexFunction != position (e.g. template
    default -1). Removed dead code: struct fields hasDifferentModelForBottom,
    typeDiffPhase, tMinLeaf/tMaxLeaf/standardDeviationVector,
    diffuseTransmittanceAccelerationFactor/bottom... (v6 dropped the XML
    attribute in item 22; the FoliarProperty fields were write-only), the
    _hotSpotFactorDistributionFunctionVector member + accessors, the unused
    reflectance/transmittance/acceleration getters, and the dead free
    resizePhaseParametersVectors declaration (old Phase.hpp:165).
    initFoliarModel(numberOfSpectralBands, numberOfDirections) only resets
    the common (direction-set) vectors and the single slot now.
24. CONTEXT.md protocol/pitfall update (this session, agreed with owner):
    plain-text patch chunks are sent in BATCHES OF AT MOST 4 CHUNKS PER
    MESSAGE (session memory limits -- observed on the 12-chunk item-23
    patch); new pitfall (g) recorded (duplicated bare "-" lines, dropped
    whitespace-only context lines at chunk seams); receiver command
    checklist added as protocol point 7; the `git diff -w` empty gate is
    documented for trees that differ only by whitespace (item 14/23
    precedent -- the authoritative tree-hash gate then reports a different
    hash, e.g. 608ca5ff vs 0e9bfb0a for item 23).
25. VegetationVolumeMaterials struct deleted (this session): it only provided
    lifetime grouping -- FoliarComputation/LADComputation hold references into
    FoliarModel, so the three must be co-owned with foliarModel destroyed last.
    processVegetationVolumeMaterials() was useless (only allocated the objects +
    testIfUseSun); its content moved into VegetationMaterialWriter::processAll(),
    which now declares the foliar objects as locals (FoliarModel foliarModel;
    FoliarComputation foliarComputation(foliarModel); LADComputation
    ladComputation(foliarModel); FTFoliar fTFoliar; useSpectralIrradiance...).
    They CANNOT be locals of treat(): treat() runs per model while
    prepareVegetationDirectionSet() (called from processAll on direction-set
    change) initializes the shared per-direction-set state they reuse. The dead
    pointsListSpec/pointsListDiff members went away with the struct (treat()
    already had its own locals). processAll/treat/prepareVegetationDirectionSet
    now take the individual refs instead of the struct; the Phase.cpp call site
    is just vegetationWriter.processAll(genDTO, pkmg, outCoeffSpecProperties).
26. testIfUseSun RESTORED to the PhaseOld rule minus the LiDAR term (this
    session, owner decision): useSpectralIrradianceForReflectance[band] =
    PhaseProperty::getWeightingOfReflectanceParameters() &&
    PhaseProperty::getIrradianceFromDatabaseComputationMethod() == 0.
    getCalculatorMethod() != 2 dropped: in v6 LiDAR is its own light source
    and the user controls sun weighting via weightReflectanceParameters.
    VegetationMaterialWriter.cpp testIfUseSun now matches
    SurfaceMaterialProcessor::computeUseSpectralIrradiance exactly.
    Diagnosis (git archaeology): PhaseOld/src/Phase.cpp:962 had the full
    PhaseOld rule (weighting && calculatorMethod != 2 && irrFromDB == 0)
    shared by surface and foliar; public cfa3288 was already broken (call,
    no definition); the Thermal-domain variant was written at 30ea479 and
    recorded as "OWNER: confirm" in item 9. Regression vs PhaseOld, now
    fixed, in 3 cases that used to sun-weight foliar reflectance anyway:
    weighting disabled, LiDAR mode, non-database irradiance.
27. Free foliar helpers moved from Phase.hpp / Phase.cpp / PhaseVegetation.cpp
    into VegetationMaterialWriter.cpp as file-static functions (this session,
    owner request): getUnderstoryDirectionSetIndex,
    fillFoliarModelMultiplicativeFactors (+ its static helper
    fillFoliarModelFaceMultiplicativeFactors), prepareVegetationDirectionSet,
    computeLadDataForModel, readBioClimaticFile,
    computeAndWriteAverageBioClimaticProfile. Each had VegetationMaterialWriter
    as its only caller (verified repo-wide, PhaseOld excluded).
    buildFoliarOpticalPropertyParameters STAYS public in PhaseVegetation.cpp:
    also called from Phase.cpp createDatabasesReadingProperties(). Dead
    declarations removed from Phase.hpp: computeAverageEta and the free
    writeFoliar (no definition, no callers -- the writer calls the
    FoliarComputation::writeFoliar method). Note: foliarPrecomputing /
    numberOfAngularSectors / printNumberOfFoliarModels are still declared in
    Phase.hpp and defined in Phase.cpp; their only caller is now the moved
    prepareVegetationDirectionSet() -- candidates for a later pass.
    readMultiplicativeFactor stays (5 surface call sites in Phase.cpp).
28. _tModulo zero-division fix (this session, owner chose option b): after the
    owner removed the setParametersForPrintingProgress() call from
    prepareVegetationDirectionSet (commit c8ca7fd), _tModulo had no caller
    left and stayed 0, so checkProgress() (PhaseProperty.hpp:170) would
    divide by zero (SIGFPE) on the first reflectance DB read. Fixed by
    initializing _tModulo = 1 (PhaseProperty.cpp). Note the bug was latent
    before too: the only caller lived in the vegetation path, which runs
    only when vegetation models exist (surfaces are processed after, at
    Phase.cpp:2141 vs 2084). See the MODULE PROGRESS REPORT TODO.
29. treatSpecular converted into phase::SpecularMaterialWriter (this session):
    new Phase/include/materials/SpecularMaterialWriter.{hpp,cpp} modeled on
    RPVMaterialWriter, registered in processSurfaceMaterials for
    phsdata::SurfaceFunction::Type::Specular (specular entries were previously
    silently skipped: treatSpecular had no callers). Data now comes from
    phsdata::Specular: refractiveIndex databaseName + ni/nt model names,
    roughnessFactor, opticalDepth (tau), materialCharacter, OpticalLink (base
    BSDF), SpecularNodeMultiplicativeFactorForLUT (ni/nt/opticalDepth/refl/trans
    factors). Old treatSpecular + computeOpticalPropertiesSpecular deleted from
    Phase.cpp/Phase.hpp. RPV copy-paste remnants dropped: commented writeRPV
    call, unused R0/dTauMoy/albedo, v5 updatePropertyForOpticalPropertyInCoeffDiff-
    XmlFile call, hardcoded temperature DB, useDirectionalDirectTransmittance
    block (the v6 template removed that attribute). OF texture now
    "specular<i>OF" via OpticalFactorsTextureWriter (v6 SpecularMultiplicative-
    FactorForLUT owns an OpticalFactorMatrix subtree) instead of the v5
    Lambertian "l<i>OF" reuse. Emissivity on the extra simulated bands
    (Q,U,V / PSI,PSII) is now zero-padded like the other writers (legacy padded
    with 1). The "notImpementedYet" base-material literal is kept for output
    parity.
30. CONTEXT.md rules added (this session, owner request): protocol point 8
    (corrections fix only harmful errors; whitespace/tabulation mangling is
    benign and covered by --ignore-whitespace + tree/diff-w gates);
    handoff items 7 (diagnostic first, ask owner before coding) and 8
    (sandbox /workspace+/tmp are ephemeral -- wipeout observed 2026-11-26;
    the pushed repo is the only durable state, keep changes committed so
    patches are regenerable).
31. Mixed material -> phase::MixedMaterialWriter (this session): each
    MaterialWriter now exposes static getMaterialName(indexFunction) and builds
    its keyRoot from it, so mixed links can reference the exact LuxCore material
    name. SurfaceMaterialProcessor gained a per-type name-provider registry
    (auto-filled by the template registerWriter), surfaceTypeFromXmlType()
    (XML/globalReferences type -> phsdata Type: 0,2,4,11,13,22,23) and
    materialNameFor(xmlType, index). MixedMaterialWriter resolves
    FirstProperty/SecondProperty links through the processor and validates them
    against genDTO._surfaceMaterials.surfaceOpticalFunctions; volume links exit
    -6, unknown/unregistered -7 (old code silently wrote "notImplementedYet"
    for Hapke; Hapke/Hapke2 links now resolve to "Hapke"/"Hapke2_" names).
    Old treatMixedMaterial + getMaterialName (Phase.cpp/Phase.hpp) and
    PhaseDAO::readCoeffDiffParametersForMixedMaterial{,XML} deleted.

32. Specular base-material link resolved through the shared name registry (this
    session): SurfaceMaterialProcessor gained referencedMaterialName(xmlType,
    indexOpticalLink, genDTO) -- volume links (AIR_FP/FOLIAIRE/MIX_VOLUME) exit
    -6, missing/unknown/unregistered references exit -7, otherwise it returns
    materialNameFor(xmlType, index). MixedMaterialWriter::referencedMaterialName
    now delegates to it. SpecularMaterialWriter holds the processor (new ctor
    param; registration in Phase.cpp updated) and writeLuxCoreMaterial writes
    the "base" key via the resolver instead of the hand-rolled prefix+index
    mapping inherited from PhaseOld treatSpecular (which emitted
    "notImpementedYet0" for Hapke/mixed and silently "lambertian0" for
    everything else). Behavior change vs the item-29 output: Hapke base ->
    "Hapke<i>", mixed base -> "mixedMat<i>", specular base -> "specular<i>",
    PhaseExtern base -> exit(-7) until treatPhaseExtern gets a writer,
    volume/unknown link -> exit(-6)/(-7); Lambertian and RPV bases are
    byte-identical to before. Also fixed the misplaced treat() doc comment in
    LambertianMaterialWriter.hpp (deferred from item 31).

33. PhaseExtern -> phase::DiscreteBSDFMaterialWriter (this session): the last
    treat* became a MaterialWriter. PhaseExternComputation (header-only) was
    moved to Phase/include/materials/DiscreteBSDFMaterialWriter.hpp (+ .cpp in
    src/materials, added to CMakeLists) as the private computation core of the
    new class, renamed and wrapped in namespace phase; helpers made const
    (_binaryFile is now mutable). New public API: static
    getMaterialName(i) = "DiscreteBSDF"+i and treat() matching the
    MaterialHandler signature; registered for Type::DiscreteBSDF in
    processSurfaceMaterials (this also registers the name provider, so
    materialNameFor(PHASE_EXTERN=11, i) now works for specular/mixed links).
    treat() resolves the direction set from the v6 DirectionSetLink
    (genDTO._directionSet[link]._directions, exit -7 if out of range) instead
    of a listDirections argument, builds PhaseExternDatabaseParameters from
    phsdata (databaseName/modelName, exit -7 if missing), populates it via
    PhaseProperty::readReflectanceParameters, runs the multi-direction
    interpolation into <indexFunction>.phaseExternData.bin, and writes the 3
    legacy LuxCore keys under the renamed keyRoot: type="DiscreteBSDF",
    dataBase="<indexFunction>.phaseExternData", generator="phase" (the custom
    LuxCore consumer is adapted on the owner side). Deleted: old
    treatPhaseExtern/computeOpticalPropertiesPhaseExtern/writeTreatPhaseExtern
    (Phase.cpp/Phase.hpp), the PHASE EXTERN block of
    createDatabasesReadingProperties, PhaseDAO::readCoeffDiffParametersFor-
    PhaseExtern{,XML}, and phaseExtern/PhaseExternComputation.hpp.
    NOT done (deferred): addPhaseExternToDatabase/AddPhaseExtern (v6.1, DB
    population from text file is an external program's job for now);
    PhaseProperty::getNumberOfPhaseExternModels() and similar global static
    counts are still used by writePhasePropertiesNumberOfModels -- cleaning
    PhaseProperty's globals is end-of-modernization work.
34. CONTEXT.md transfer-protocol update (this session, after item 33 was
    pushed by the owner as 3f10191, tree f7a4875052d6db68863768e932281e5531ed5b14):
    new pitfall (h) "memory panic" (sender-side long-payload corruption and
    tool-output-vs-message-text confusion), new protocol point 9 (generic
    fixlines.py line-repair script with 'S-E:N' ranges handling
    too-many/not-enough lines; stored in transfer/scripts/ of the
    AICommunications repo, pushed by the owner), new handoff checklist item 9
    (one chunk per message, <=50 b64 lines per chunk, per-chunk sha256,
    repair only the bad lines), and a sub-split clause in protocol point 4.
    Item-33 transfer itself was base64 with 3 corrupted chunks (ac/ad/af),
    repaired iteratively (split into 2x50 sub-chunks, script/data separation,
    double-encoded data files around flip-trigger sequences like "Ki8K");
    after repair all per-chunk sha256 matched and the reassembled patch
    decoded to sha256 3f17446c991ea9d0a4cf3c79930e12897c229763a38eb48c7c360b3dec3e1fdd.
35. Temporary-database self-destruct moved into the owning writers (this
    session, diagnostic approved by owner): new
    PhaseUtils::destroySelfDestructDatabases(opticalProperty) helper
    (PhaseUtils.hpp/.cpp; bottom DB first, WATER_* types skipped, exists
    guard) called at the end of every surface MaterialWriter::treat() --
    Lambertian, Hapke1981, Hapke2012, RPV, Specular, DiscreteBSDF -- both on
    the success path and the prepareDatabase-failure path, and at the end of
    VegetationMaterialWriter::treat() per understory model (after the last
    use of foliarPropertyParameters). Deleted the old end-of-execute_batchPhase
    selfDestruct loop and createDatabasesReadingProperties (def in Phase.cpp,
    decl in Phase.hpp): the writers' OpticalPropertyParameters were local, so
    the rebuilt list only covered foliar and surface-lambertian prospect/marmit
    uuid DBs leaked until the executePhase temp-dir wipe. Diagnostic evidence:
    DB files are read exactly once inside the owning writer
    (readReflectanceParameters has no other callers; FoliarComputation and
    PhasePolarization use in-memory values only); temp DB names are per-material
    uuids; shared DBs are never flagged. Marmit-failure partial uuid DB is
    removed in LambertianMaterialWriter::prepareDatabase. The executePhase
    temp-dir wipe stays as safety net. Side effect: the old-DAO specular reads
    (readCoeffDiffParametersForSpecular / readDirectionalDirectTransmittance-
    ForSpecular / getNumberOfSpecularModels) that lived only in
    createDatabasesReadingProperties are gone.
36. Dead-code removal, Phase.cpp pass (this session, diagnostic approved by
    owner): deleted 7 uncalled top-level functions from Phase.cpp --
    removePreviousPhaseKeys (its call sites were already commented out in
    PhaseOld), printNumberOfFoliarModels, writePhasePropertiesNumberOfModels
    (was the only writer of the per-type cleNombreFonctionDePhase count keys
    in phase.properties.txt -- owner confirmed no consumer reads them, not in
    v5 nor v6), readMultiplicativeFactor (superseded by
    fillFoliarModelMultiplicativeFactors / OpticalFactorsTextureWriter),
    writeSpecular (surface specular keys; only FoliarComputation.cpp still
    writes isSpecularKey), readLiDAR (LIDAR blocks of executePhase are
    commented out), writeAtmosphereWithDatabase (dead even in PhaseOld; the
    NetCDF twin writeAtmosphereNcWithDatabase stays, called under #ifdef) --
    plus their declarations in Phase.hpp and the dead decls free_var,
    computeLambdaEquivalent, treatHapke2. Remaining for later passes:
    treatHapke (PhaseSurfaces.cpp:10 + decl), PhaseDAO::readLiDARXML (now
    uncalled), PhaseProperty::getNumberOf*Models() statics (their last users
    were the two deleted print/write functions). TODOs updated below.
37. Dead-code removal, PhaseDAO pass (this session, diagnostic approved by
    owner): call-graph analysis over the 74 PhaseDAO:: definitions in
    PhaseDAO.cpp (live roots = callers outside PhaseDAO.cpp) gave 39 dead
    methods, all legacy v5 XML readers: prospect/fluorescence flags
    (ForIsProspectUseLambertian, ForLambertianFluspect, ForFoliarFluspect),
    coeff-diff readers + XML twins (SpecularLambertian, RPVThetaMax,
    RPVSpecular, Hapke, HapkeSpecular, Hapke2, Hapke2Specular, Specular,
    SpecularMaterial/Roughness/Tau + XML, RPV), multiplicative factors
    (Lambertien/Specular/Hapke/Hapke2/RPV + XML), water readers
    (WaterMode/WaterUserDefinedForBand/WaterFile/WaterDatabases -- water
    materials superseded by Specular, cf. treatWater removal), directional
    direct transmittance readers (Lambertian/Specular/Hapke/Hapke2/RPV),
    readParametersForTemperature, readLiDARXML. Deleted all 39 definitions
    (PhaseDAO.cpp 2306 -> ~1550 lines) and their PhaseDAO.hpp declarations.
    Live DAO surface afterwards: the v6 inputs (Phase/src/inputs/*), the
    Phase.cpp entry calls, and PhaseSurfaces.cpp:116 (Lambertian optical
    factors). No behavior change (v5 sections replaced by phsdata loaders).
38. Dead-code removal, PhaseSurfaces pass (this session, diagnostic approved
    by owner): PhaseSurfaces.cpp contained exactly 4 functions forming one
    dead tree rooted at treatHapke (0 callers; Hapke1981MaterialWriter
    replaced it) -- treatHapke, computeOpticalPropertiesHapke,
    computeAlbedodTauMoyHapke, testHapkeAlbedo. Part 1 (delete
    Phase/src/PhaseSurfaces.cpp + its CMakeLists.txt entry) was done and
    pushed by the owner as 3b5d00c. This commit completes the item: deleted
    computeSpecular (Phase.cpp, only caller was PhaseSurfaces.cpp:219) +
    its Phase.hpp decl, deleted PhaseDAO::readCoeffDiffParametersForLambertian-
    OpticalFactors (PhaseDAO.cpp, its last caller was the old treatHapke's
    lambertian-OF-with-hapke-index block, PhaseSurfaces.cpp:116 -- superseded
    by Hapke1981MaterialWriter's phsdata/OpticalFactorsTextureWriter path,
    texture h1981<i>OF, v6 template has its own Hapke OF subtree) + its
    PhaseDAO.hpp decl, and removed the 15 dead Phase.hpp decl blocks
    (computeSpecular, computeOpticalPropertiesLambertian, the whole
    /* Hapke */ and /* RPV */ sections). readCoeffDiffParametersOpticalFactors-
    XML and readCoeffDiffParametersForFluidOpticalFactors STAY (fluid path
    in treatFluid is the last remaining PhaseDAO call site).
    Newly dead, left for the PhaseProperty-statics pass:
    PhaseProperty::computeSpecularAlbedo (inline, only caller was
    computeSpecular).
39. Dead-code removal, PhaseProperty pass (this session, diagnostic approved
    by owner as "Option A"): removed the 6 static
    _multiplicativeFactorFor{Rpv,Specular,WaterInterface,Lambertien,Hapke,
    Hapke2} vectors and the static _reflectanceModelsParameters struct from
    PhaseProperty (hpp decls + PhaseProperty.cpp defs) together with all
    their dead inline accessors (86 uncalled methods + dead reinit() +
    dead setParametersForPrintingProgress() + dead resizeForMultiplicative-
    FactorforLUT/resizePhaseParametersVectors; ~560 hpp lines gone) and the
    7 legacy struct definitions in PhaseStructure.hpp (used nowhere else).
    _reflectanceModelsParameters is replaced by 4 plain static counters
    (_numberOfLambertianModels, _numberOfEquivalentLambertianModels,
    _numberOfFoliarModels, _numberOfPhaseExternModels + cpp defs). Kept
    live accessors: set/getNumberOf{Lambertian,Foliar,PhaseExtern}Models and
    getNewEquivalentLambertianModelIndex (body rewritten to
    "return _numberOfLambertianModels + _numberOfEquivalentLambertianModels++;",
    still called twice from VegetationMaterialWriter for the equivalent-
    lambertian indices). PhaseDAO::readNumberOfOpticalPropertiesModelsXML now
    sets only the 3 kept counts (Lambertian/Foliar/PhaseExtern; the other 6
    setNumberOf* calls deleted -- their values were read only by dead code).
    Also removed the commented-out PhaseProperty::reinit() call in Phase.cpp
    and the orphaned free-function decl buildFoliarOpticalPropertyParameters
    in Phase.hpp (leftover of 9ce2d65). No behavior change: all deleted
    accessors had zero call sites in Phase/ (PhaseOld/ is not built).
40. Model counts ported to phsdata + PhaseProperty statics finish (this
    session; diagnostic re-verified by a fresh session before implementation,
    owner-approved): new phsdata::SurfacesMaterials::countOfType(Type) helper
    counts surfaceOpticalFunctions by SurfaceFunction::Type. The 3 model
    counts now come from genDTO: foliar presence = !understoryMultiFunctions
    .empty() at Phase.cpp (cleanAndCreateDirectory now takes genDTO,
    foliarPrecomputing) and VegetationMaterialWriter::prepareVegetation-
    DirectionSet; phase-extern count = countOfType(DiscreteBSDF) in
    cleanAndCreateDirectory. Deleted PhaseDAO::readNumberOfOpticalProperties-
    Models{,XML} (cpp + hpp decls) and the Phase.cpp call -- the last
    Coeff_diff.* count reads; only the fluid OF reader remains in PhaseDAO.
    The equivalent-lambertian counter moved out of PhaseProperty into
    VegetationMaterialWriter (_nextEquivalentLambertianIndex member, init in
    processAll() from countOfType(Lambertian), used in treat()) -- fixes the
    v6 bug where equivalent lambertians were named lambertian0... and
    overwrote real lambertians (base was 0 because the v5 count read returned
    0 on absent Coeff_diff keys). Deleted the 4 counter statics + 7 accessors
    from PhaseProperty (hpp+cpp), dead computeSpecularAlbedo (hpp decl-only,
    zero callers), and the stale "// Id reinit" comment. Behavior changes
    (validated by owner as intended, v6-only): equivalent-lambertian indices
    now start at the true lambertian count; initFluorescenceMatrix() now runs
    for v6 vegetation runs with fluorescence on; createOutputDirectory(
    lib_phase) also triggers on vegetation presence. Note: checkProgress()/
    _t* are LIVE (called from readReflectanceParametersPerThread, spawned by
    readReflectanceParameters from all material writers; setTimeInit at
    Phase.cpp) -- the earlier "UNCALLED" note in the MODULE PROGRESS REPORT
    TODO was wrong, corrected below.
41. Fluid path, step 1 (this session, diagnostic owner-approved): new phsdata
    storage for the v6 fluid format -- air/AirFunction.hpp (functionName,
    indexFunction, databaseName, modelName, useMultiplicativeFactorForLUT,
    optional AirFunctionNodeMultiplicativeFactorForLUT) and
    air/AirMultiplicativeFactor.hpp (AirMultiplicativeFactor with
    albedo/sigma/multiplicativeFactor1-3 on top of the shared
    MultiplicativeFactor base; AirMultiplicativeFactorList), mirroring the
    lambertian/understory factor pairs. VolumesMaterials gains
    airMultiFunctions, loaded from Materials.Volumes.AirMultiFunctions, so
    fluids land in genDTO._volumesMaterials.airMultiFunctions with no genDTO
    change (parseOpticalMaterials already loads Materials.Volumes). v6 renames
    vs v5: ident->functionName, ModelName->modelName, lowercase
    opticalFactorMatrix+duplicateFirstMatrixLayer -> OpticalFactorMatrix with
    VoxelNumber/CellDimensions (owner: duplicateFirstMatrixLayer is obsolete,
    2D-vs-3D is now expressed by VoxelNumber, and the custom LuxCore has no
    more inputsDuplication key). Steps 2-4 (populate from phsdata replacing
    PhaseDAO::readAirPhaseFunctions + readCoeffDiffParametersForFluidOptical-
    Factors, FluidMaterialWriter, uniformisation) still open.
42. Fluid path, step 2 (this session, diagnostic owner-approved): the
    airPhaseFunctions vector is now populated from phsdata instead of PhaseDAO.
    New AirPhaseFunction::initFromPhsdata(const phsdata::AirFunction&) maps the
    v6 storage (functionName/databaseName/modelName -> _name/_database/
    _parametersFilePath, indexFunction -> _index, useMultiplicativeFactorForLUT,
    and the per-band albedo/sigma/multiplicativeFactor1-3 from
    nodeMultiplicativeFactor->factors one-to-one with the spectral bands,
    vectors pre-sized to 1. by the constructor). execute_batchPhase
    (Phase.cpp) loops genDTO._volumesMaterials.airMultiFunctions and calls it.
    Deleted PhaseDAO::readAirPhaseFunctions{,XML} (cpp + hpp decls) -- the v5
    Coeff_diff.Volumes.AirMultiFunctions reader. readFileData/treatFluid
    unchanged. Not touched: readCoeffDiffParametersForFluidOpticalFactors (the
    last PhaseDAO call site, Phase.cpp treatFluid) -- step 3. Open idea kept in
    TODOs: validate/re-index indexFunction after all materials are read (the
    v6 template default -1 is an upstream error placeholder; indices need only
    be unique per type, not contiguous -- same strategy as
    _nextEquivalentLambertianIndex).
43. Fluid path, step 3 (this session, diagnostic owner-approved): new
    phase::FluidMaterialWriter (materials/FluidMaterialWriter.{hpp,cpp},
    registered in CMakeLists.txt) -- the old treatFluid moved out of Phase.cpp:
    processAll() writes the AIR_FP count key and loops the airPhaseFunctions,
    private treat() holds the old loop body (scene.op.volumes.fluid_<i>.* keys,
    readFileData, TTHG/Rayleigh coefficient streams with the pol/fluo padding).
    The optical-factors texture block no longer reads PhaseDAO: it uses
    AirPhaseFunction::getPhsdata() (new member _phsdata set by initFromPhsdata;
    nullptr for the BOA atmosphere functions) and the shared
    OpticalFactorsTextureWriter::writeTexture, same pattern as the lambertian
    writer -- texture name f<index>OF. Deleted the last Coeff_diff.* readers:
    PhaseDAO::readCoeffDiffParametersForFluidOpticalFactors and
    readCoeffDiffParametersOpticalFactorsXML (cpp + hpp decls), plus the
    now-unused struct OpticalFactorParameters (PhaseStructure.hpp). PhaseDAO
    now has zero Coeff_diff.* readers left. Behavior changes (owner-confirmed direction): texture
    type key is matrix3d (shared writer) instead of opticalFactors; no more
    inputs/inputsDuplication keys (custom LuxCore dropped inputsDuplication;
    2D-vs-3D via the OFM VoxelNumber keys written by writeVoxelKeys); the
    pol/fluo padding of the OF inputs list is NOT reproduced (same gap as the
    other writers -- step 4). Step 4 remains: uniformise FluidMaterialWriter
    with the other MaterialWriters + Atmosphere/BOA block rework.
44. Atmosphere/BOA block rework (this session, diagnostic owner-approved): the
    BOA air phase functions are now processed LOCALLY in processingAtmosphere
    and never returned to execute_batchPhase -- the airPhaseFunctions vector
    now carries only the XML fluids. processingAtmosphere no longer takes the
    vector; inside the airInEarthSceneDefinedForRadiativeTransfer block it
    builds a local FluidMaterialWriter and calls treat() for the molecule and
    each aerosol, with indices from a local counter starting at
    genDTO._volumesMaterials.airMultiFunctions.size() (same strategy as
    _nextEquivalentLambertianIndex); the molecules/aerosols indice keys are
    written there with those indices, and the new genDTO field
    numberOfAtmosphereAirPhaseFunctions counts them. cleanAndCreateDirectory's
    isAirFunctionEmpty is now airPhaseFunctions.empty() &&
    numberOfAtmosphereAirPhaseFunctions == 0 (same semantics). BOA AirPhase-
    Function ctors now use genDTO.numberOfSpectralBands (not the PhaseProperty
    static). FluidMaterialWriter::treat() is now public; the
    cleNombreFonctionDePhase count-key write in processAll() was REMOVED
    (owner 2026-12-03: v6 consumers count uniquely-named material keys directly,
    optionally split by .type -- more robust than a counter).
45. Fluid path: _phsdata removed from AirPhaseFunction + albedo/sigma MF folded
    in readFileData (this session, owner-approved after check): the only
    consumers of getAlbedo/SigmaForBand * getAlbedo/SigmaMultiplicativeFactor-
    ForBand were the 6 lines in FluidMaterialWriter's writeLuxCore*Material.
    BOA atmosphere APFs always have MF=1 (ctor defaults, readFileData never
    called for them), so folding the MF into _albedoPerBand/_sigmaPerBand at
    the end of readFileData's per-band loop (same pattern as the parameter MF
    applied when building the AirLaw) is a no-op for BOA and exact for XML
    fluids (MF=1 when useMultiplicativeFactorForLUT=0). writeLuxCore*Material
    now use plain getAlbedoForBand/getSigmaForBand. The raw _phsdata member and
    getPhsdata() are gone: treat()/writeLuxCoreMaterial() take an explicit
    const phsdata::AirFunction* (nullptr for BOA; processAll passes
    genDTO._volumesMaterials.airMultiFunctions[i] by position; the Phase.cpp
    BOA call sites pass nullptr). keyRootMat removed (was unused). Dead albedo/
    sigma MF getters/vectors remain in AirPhaseFunction for the containers/air
    dead-code sweep.

46. Fluid path, step 4a (this session, owner-approved diagnostic): the
    std::vector<AirPhaseFunction> airPhaseFunctions is dropped entirely.
    AirPhaseFunction keeps only _airLaw/_albedoPerBand/_sigmaPerBand and a
    default ctor; readFileData(lambmin, lambmax, const phsdata::AirFunction&)
    reads databaseName/modelName and folds the per-band multiplicative factors
    from the phsdata storage (initFromPhsdata, writeData, computeScatteringFunction,
    the name/database/index/MF members and accessors deleted). The output index
    is now an explicit parameter of FluidMaterialWriter::writeLuxCoreMaterial
    (airFunction->indexFunction for XML fluids, the BOA local counter for the
    atmosphere functions -- owner-approved), so _index/setIndex/getIndex are
    gone; treat() declares the AirPhaseFunction locally and processAll loops
    genDTO._volumesMaterials.airMultiFunctions directly (pkmg/outCoeffSpecProperties
    params dropped too, unused since item 44). Phase.cpp loses the vector, the
    initFromPhsdata block and the PhaseProperty::getNumberOfSpectralBands() ctor
    arg at the singleAerosolAFP site. Also deleted in the same pass: the 3 dead
    fluid functions in PhasePolarization.hpp (they used the removed accessors)
    and the stale 6-param processingAtmosphere declaration in Phase.hpp (the
    definition/call use 4 params). Behavior unchanged: same keys, indices, order.
47. Fluid writers use the shared luxcore helpers + v0-duplication bug fix (this
    session, owner-approved diagnostic): FluidMaterialWriter::writeLuxCoreHenyey-
    GreensteinMaterial and ::writeLuxCoreRayleighMaterial now build their
    coefficient/absorption/scattering streams with phase::luxcore::appendPerBand-
    Duplicated (setprecision(15), per-band lambdas) instead of the hand-rolled
    base loop + polarization/fluorescence repeat blocks -- same values, same
    extra-band order, same output format as the surface writers. BUG FIX
    (owner-found): the surface writers seeded each stream with `os << v(0);`
    before appendPerBandDuplicated/ZeroPadded, which already loops over ALL
    bands -- band 0 was emitted twice (emissivity: 1. twice). The 33 seed lines
    removed from Lambertian (3), RPV (7), Hapke1981 (9), Hapke2012 (8),
    Specular (6); the fluid writers never had the seed. Streams now start with
    a leading space (" v0 v1 ..."), harmless for whitespace-tokenized LuxCore
    properties. Output values otherwise unchanged.
48. OF texture pol/fluo padding (this session, owner-approved diagnostic):
    OpticalFactorsTextureWriter::writeBinaryFile now allocates
    nbVoxels * nbBands * (1 + luxcore::nbExtraSimulatedBands()) floats and, after
    filling the real band slots, duplicates the real bands into each extra
    simulated band slot (voxel-major, bands interleaved; stride = totalBands).
    fillFromOpticalFactorFile takes (nbRealBands, bandStride, bandOffset) and only
    fills real-band slots. No pol/fluo -> binary byte-identical to before. Covers
    all 7 material writers (single writeTexture path). Note (owner): the
    nbSpectralBands config key uses multiplicative modeFactor (pol x4, fluo x3)
    while the streams/OF use additive 1+3 / 1+2 -- pol and fluo are strictly
    exclusive in the custom LuxCore for now, quirk out of scope.
49. INDEX VALIDATION fool's guard (this session, owner-approved diagnostic):
    new PhaseDAO::validateMaterialIndices(genDTO), called in readMaterials()
    right after parseOpticalMaterials (before any writer runs). Per material
    group (each surface Type, UnderstoryMulti, AirFunction), any indexFunction
    that is the XML -1 placeholder (parsed as UINT_MAX) or duplicated is
    reassigned to the smallest unused index, with a cerr warning naming the
    material and old->new index; the first occurrence of a duplicate keeps it.
    Well-formed XML -> no change, no output. Related counter fixes (real
    collision risk with sparse-but-unique indices): equivalent-lambertian
    counter now seeded from SurfacesMaterials::nextFreeIndexOfType(Lambertian)
    (max index + 1) instead of countOfType, and the BOA atmosphere counter from
    VolumesMaterials::nextFreeAirIndex() instead of airMultiFunctions.size().
50. V6 ATMOSPHERE READER (this session, owner-approved diagnostic): new
    phsdata::Atmosphere / phsdata::AtmosphereAerosol storage
    (Phase/include/inputs/storage/Atmosphere.hpp) with loadFromParameters
    reading the v6 atmosphere.xml root node (Atmosphere.* keys), loaded via
    new PhaseDAO::parseAtmosphere(genDTO) (src/inputs/PhaseIOAtmosphere.cpp,
    called in readPhaseParameters after readMaterials). Covers everything the
    v5 reader read plus the new v6 items: indexTypeLink, DirectionSetLink
    (transfer_TOAtoBOA==2 branch), atmosphericRadiativeTransfer,
    hasImportedTransferFunctionsFile, AtmosphereGeometry (heightOfSensor +
    flattened MidAtmosphere zAI/hCFAI, UpperAtmosphere zHA/hCFHA), HybridAtmosphere
    isRadiativeTransfertInBottomAtmosphereDefined, and per-aerosol databaseName /
    minimumNumberOfDivisions. NOT yet read (v6-only subtrees, see TODO): IgnoredGas
    / FillH2O, AtmosphereComponents, AtmosphereExpertModeZone, HybridAtmosphere
    CellDimensions, IsRadiativeTransfertInBottomAtmosphere, HybridAtmosphereBRFMap,
    MonteCarloAtmosphere / AtmosphereBackgroundProperties, AtmosphericOpticalPropertyModel
    gasGroup / correctionBandModel / ignoreGasForExtrapolation, AtmosphereBOAIA is
    stored but unused downstream.
    PhaseDAO::readAtmosphereParameters[XML] now takes genDTO and maps
    genDTO._atmosphere onto the legacy AtmosphereParameters (consumers
    unchanged); the dead local atmosphereRTmode read is gone -- genDTO.atmosphereRTmode
    is now set from the v6 AtmosphereRadiativeTransfer key, and
    atmosphereParameters._directionSetIndex from DirectionSetLink.
    Cross-file staging in genDTO (temporary, see TODO): sceneAltitude (read in
    readPhaseParametersXML from SceneGeometry.LatLon.altitude, v5 fallback
    Maket.LatLon.altitude; sceneGeometry.xml + sources.xml added to initXMLs),
    and in readIrradianceParametersXML the raw pieces irradianceModeFromSources /
    hasIlluminationFile / hasFtiFile. fullyPrecomputed is now EVALUATED IN
    processingAtmosphere (Phase.cpp) after both readers, instead of inside the
    v5 atmosphere reader.
51. V6 SOURCES / IRRADIANCE READER SPLIT (this session, owner-approved diagnostic):
    new phsdata::Sources / PrimaryIlluminationSource / NodeIlluminationMode /
    IrradianceDatabaseNode / SpectralIrradianceValue storage
    (Phase/include/inputs/storage/Sources.hpp) reading the v6 sources.xml root
    node, loaded via new PhaseDAO::parseSources(genDTO)
    (src/inputs/PhaseIOSources.cpp, called in readPhaseParameters after
    parseAtmosphere). Only the NodeIlluminationMode subtree is modeled (the sun
    definition and secondary sources stay with their future readers).
    v6 mapping notes: SpectralIrradiance.CommonParameters flattened into
    SpectralIrradiance attributes (irraDef etc.), SpectralIrradianceValue "Skyl"
    renamed "skyl". PhaseDAO::readIrradianceParameters is now the pure LOADER:
    readIrradianceParametersXML is deleted, the mode tests
    (irradianceMode, transfer_TOAtoBOA from genDTO._atmosphere) and the
    PhaseProperty::set* side effects live in the loader, and the dead
    isOverrideBandIrradiance() helper + solar-noise branches are gone.
    The temporary genDTO staging fields irradianceModeFromSources /
    hasIlluminationFile / hasFtiFile are removed; fullyPrecomputed in
    processingAtmosphere now reads genDTO._sources directly. genDTO.sceneAltitude
    staging remains (sceneGeometry reader is a later task).
52. PHASE 1 OF AtmosphereParameters REMOVAL (this session, owner-approved
    diagnostic): processingAtmosphere (Phase.cpp) no longer holds an
    AtmosphereParameters for its own logic -- it uses genDTO._atmosphere
    (phsdata::Atmosphere) directly: directionSetLink.indexDirectionSetLink,
    transferTOAtoBOA, typeOfAtmosphere, databaseName, fullyPrecomputed (computed
    here into atm.fullyPrecomputed), isAtmosphereDefined()/numberOfAerosol()/
    minNumberOfDivisions() helpers, isRadiativeTransfertInBottomAtmosphereDefined,
    and genDTO.atmosphereRTmode is set from the v6 atmosphericRadiativeTransfer
    key here. phsdata::Atmosphere gained a runtime/derived section
    (fullyPrecomputed, numberOfAbsorbingGas, hgG1/hgG2/hgA, aerosolProfil, mus,
    muPrime*/mPrime*, mPrime*PerDirection) so callees can migrate in phase 2.
    The old PhaseDAO::readAtmosphereParameters[XML] is replaced by the adapter
    PhaseDAO::mapLegacyAtmosphereParameters (PhaseIOAtmosphere.cpp), used in
    processingAtmosphere ONLY to feed the not-yet-migrated callees
    (getIdsInAtmosphericTablesFromGasTable, executeAtmosphereWithDatabase,
    executeAtmosphereNcWithoutDatabase), after the LiDAR disable so it sees the
    zeroed transfer_TOAtoBOA like v5. PHASE 2 (see TODO): switch those callees
    and the ~15 PhaseProperty functions to phsdata::Atmosphere, then delete the
    adapter, setDefaultAtmosphereParameters and the AtmosphereParameters struct.
53. PHASE 2a OF AtmosphereParameters REMOVAL (this session): phsdata::Atmosphere
    completed for phase 2 -- added sceneAltitude (read in parseAtmosphere from
    SceneGeometry.LatLon.altitude, v5 fallback Maket.LatLon.altitude; the
    genDTO.sceneAltitude staging is deleted), the water runtime state
    (userDefinedWaterTable/Following, userDefinedWaterFactor/Following,
    userDefinedWaterIsLowerThanFirstDBValue, ref_amount_H2O_*, ref_density_H2O_*,
    ref_temp_K_*) and the struct methods moved over from AtmosphereParameters
    (processMulFactorForH2O, linearInterpolateDensity_Atm_cm_per_km,
    linearInterpolateTemperature, calculateOffSetDefTemperature, with the
    defWaterAmount/amount*/waterAltitude/relativeHumidity/waterTemperature field
    renames). First leaf migrated: PhaseProperty::getIdsInAtmosphericTablesFromGasTable
    now takes const phsdata::Atmosphere& and processingAtmosphere passes atm
    directly (the legacy adapter no longer feeds it). NOTE for 2b-2d: the
    remaining leaves (findWaterColumn, treatWater, readAndProcessGroundH2Oparameters,
    computeSpectralTransmittance*, computeMPrime*, save/readHenyeyGreensteinParameters,
    readAndWriteOzone/Temperature, initializeAerosolPropertyVector) are called from
    the still-legacy executeAtmosphere*/writeAtmosphereNc* functions, so they can
    only migrate together with those callers -- the remaining sub-phases are
    file-level units, not leaf-level.
54. PHASE 2b COMPLETE - AtmosphereParameters REMOVED FROM USE (this session):
    all remaining holders migrated to phsdata::Atmosphere in one mechanical pass
    (the leaves could not move without their Phase.cpp callers, so PhaseProperty.hpp
    + AtmosphereComposition.hpp + the 3 Phase.cpp functions moved together):
    HenyeyGreensteinParameters moved from PhaseStructure.hpp into Atmosphere.hpp,
    phsdata::Atmosphere gained the per-aerosol DB-filled henleyGreensteinParameters
    vector; field renames applied (isAtmosphereDatabase->typeOfAtmosphere,
    isAtmosphereDefined()->isAtmosphereDefined(), numberOfAerosol->numberOfAerosol(),
    minimumNumberOfDivisions->minNumberOfDivisions(), h2oAmountCkeckbox->
    precipitableWaterAmountCkeckbox, ifDefAmountOtherGases->scaleOtherGases,
    mulScatMulFactor->scatMulFactor, aerosol*ForScattering/Albedo->v6 names,
    def_* water fields->v6 names, aerosol vectors->aerosols[i].*, sensorHeight->
    heightOfSensor, _directionSetIndex->directionSetLink.indexDirectionSetLink);
    the by-value boost::thread arg (PhaseProperty.hpp:1887) is now boost::cref.
    mapLegacyAtmosphereParameters, setDefaultAtmosphereParameters and the
    legacyAtmosphereParameters local are deleted; processingAtmosphere passes atm
    to executeAtmosphereWithDatabase / executeAtmosphereNcWithoutDatabase.
55. TEARDOWN: the legacy AtmosphereParameters struct is deleted from
    PhaseStructure.hpp (zero references left outside PhaseOld/).
56. V6 SECONDARY SOURCES (this session): phsdata::Sources extended with the full
    SecondaryIlluminationSource list (type/irradianceMode/indexTypeLink + the
    unidirectional/sphere/spot geometry variants + SecondaryIrradianceDatabaseNode /
    BandIrradianceFileNode / SecondarySpectralIrradiance variants), loaded by
    parseSources. readSecondarySourcesOfLightXML is deleted;
    PhaseDAO::readSecondarySourcesOfLight(genDTO, lightsContainer) is now the pure
    loader over genDTO._sources (single caller Phase.cpp updated). v6 node renames:
    irradianceDatabaseNode->SecondaryIrradianceDatabaseNode,
    SpectralIrradiances->SecondarySpectralIrradiance. indexTypeLink is stored but
    not yet resolved (needs the <Types> content of materials.xml -- next task).
    commonSkylCheckBox/commonIrradianceCheckBox deliberately skipped (GUI-only).
57. V6 MATERIAL TYPES (this session): new phsdata::MaterialType / phsdata::Types
    (Phase/include/inputs/storage/Types.hpp) loading Materials.Types of
    materials.xml (Type[i].indexType + typeName; typeColor skipped, GUI-only),
    stored as genDTO._types and loaded in parseOpticalMaterials.
    PrimaryIlluminationSource now also stores indexTypeLink. The secondary-light
    id/name at writeSecondarySourcesOfLight (Phase.cpp:1669) now resolve through
    indexTypeLink -> Types -> (indexType, typeName), falling back to the old
    OTHER_LIGHT/"OtherLight" when the link is absent or not found (guarded by
    list size, since a light can be dropped on a missing irradiance file).
    NOTE: indexType="-1" in the template is the XML placeholder (parses as
    UINT_MAX), same as indexFunction in item 49 -- no validation yet.
58. V6 readPhaseParametersXML PORTED (this session): readPhaseParametersXML is
    deleted; readPhaseParameters now calls the v6 readers parseSceneGeometry /
    parseAtmosphere / parseSources / parseProducts / parseSettings (new
    phsdata::SceneGeometry / Products / Settings in inputs/storage/, new
    PhaseIOSceneGeometry.cpp / PhaseIOProducts.cpp / PhaseIOSettings.cpp) plus
    readSpectralBandsXML (still v5, next task) and readMaterials, then runs the
    loader inline. Mappings: Phase.calculatorMethod dropped (LiDAR is a product,
    ignored by Phase); nbThreads <- Settings.nbThreads; atmosphericRadiativeTransfer
    already in parseAtmosphere (and TemperatureAtmosphere.atmosphericApparentTemperature
    added to phsdata::Atmosphere); polarization/fluorescence <- Products.SensorProducts.
    additionnalProduct (1/2; Jacobian==None for Phase); useCombinedYield <-
    Materials.useCombinedYield; fluorescence file <- Products.FluorescenceProducts...;
    outputLADFile <- Materials.Volumes.UnderstoryMultiFunctions.outputLADFile (new
    field on phsdata::VolumesMaterials); Trees/Plots <- SceneGeometry (plotType
    renamed from type); scene altitude moved from parseAtmosphere to
    parseSceneGeometry (SceneGeometry.LatLon.altitude, v5 fallback Maket).
    simulation.properties v6 keys: direction.sunTheta/Phi -> direction.sun.angles
    (pair), direction.sunCalMethod -> direction.sun.useDate (mapped 1/2), penumbra
    sunCenter.x/y/z -> direction.penumbra.sunCenter (triple). meanTemperature now
    from sources.xml IrradianceDatabaseNode (item 51 struct). NOT ported (TODO):
    SpectralDomainTir.temperatureMode (no v6 counterpart), per-material
    TemperatureFile already in phsdata::EmissionMaterials.
59. DEAD-CODE REMOVAL PASS on PhaseDAO.cpp (this session): deleted the 13 dead
    v5 surface phase-function readers (readCoeffDiffParametersFor{Lambertian,
    LambertianXML, Fluspect, SpecularLambertianXML, RPVThetaMaxXML, RPVSpecularXML,
    HapkeXML, HapkeSpecularXML, Hapke2XML, Hapke2SpecularXML, SpecularXML, RPVXML}
    and readDirectionalDirectTransmittance, ~365 lines, PhaseDAO.cpp:284-669)
    plus their declarations in PhaseDAO.hpp. Verified dead by transitive
    call-graph closure from the 5 external roots (initPhase, closePhase,
    readPhaseParameters, readIrradianceParameters, readSecondarySourcesOfLight);
    they only read v5 Coeff_diff.* keys, superseded by the item-49 material
    writers. PhaseDAO.cpp: ~1000 -> 620 lines, 11 live functions remain.
60. V6 SPECTRAL BANDS - LAST v5 XML READER PORTED (this session): new
    phsdata::SpectralInterval / phsdata::SpectralBands
    (include/inputs/storage/SpectralBands.hpp, genDTO._spectralBands) reading
    SpectralBands.SpectralIntervals.SpectralIntervalsProperties[i] of
    spectralBands.xml (meanLambda/deltaLambda/spectralDartMode identical to v5;
    emissionLawNode -> EmissionLawNode capitalization; new bandNumber attr stored).
    readSpectralBandsXML is deleted: parseSpectralBands reads the file,
    loadSpectralBands does the loading (band edges with the 0.25 clamp, emission
    law defaults mode1->PLANCK / mode2->XML, isThermalEmissionEnabled for modes
    T/T+R), called from readPhaseParameters. The v5->v6 transition of the Phase
    XML readers is now COMPLETE: no v5 keys remain outside PhaseOld/.
61. initPhase/closePhase REMOVAL (this session): every parse method is now
    self-contained (DartSAParameters::openFile + terminate): parseAtmosphere
    (atmosphere.xml), parseSources (sources.xml), parseSceneGeometry
    (sceneGeometry.xml), parseProducts (products.xml), parseSettings
    (settings.xml); readMaterials (materials.xml) and parseSpectralBands
    (spectralBands.xml) already were. initPhase/initXMLs/closePhase are deleted
    (PhaseDAO.cpp + PhaseDAO.hpp); Phase.cpp calls
    DartSAParameters::initialize(inputPath) directly instead of initPhase and no
    longer calls closePhase. The v5-only files coeff_diff.xml / phase.xml /
    maket.xml / trees.xml / plots.xml are never opened anymore, and the
    Maket.LatLon.altitude v5 fallback in phsdata::SceneGeometry is dropped (no
    retro-compatibility; handled by another module). Also noted (item 58
    follow-up): SpectralDomainTir was dropped entirely in v6 -- temperatures are
    per scene element only (phsdata::EmissionMaterials).
62. exists() vs getNbOf() FIX IN V6 READERS (this session): DartSAParameters::
    exists() only tests XML ATTRIBUTES (keyMap holds attribute paths only,
    DartXML.cpp addChilds), so exists() on a NODE always returns false; nodes
    must be tested with getNbOf(path) > 0 (nbOccurences counts element paths).
    Root nodes (children of <DartFile>) are not counted by getNbOf either and
    must not be guarded. Fixed 76 node guards exists()->getNbOf()>0 across the
    phsdata storage headers (Sources, Atmosphere, SurfacesMaterials,
    VolumesMaterials, SceneGeometry, Products, SpectralBands and the
    opticalMaterials/* subclasses) and PhaseIOOpticalMaterial.cpp
    (Materials.Surfaces/Volumes/Types); removed the 6 root-node guards in
    PhaseIOAtmosphere/PhaseIOSettings/PhaseIOSources/PhaseIOSpectralBands/
    PhaseIOProducts/PhaseIOSceneGeometry (loadFromParameters now unconditional).
    The 33 attribute guards (skyl, indexTypeLink, nbThreads, databaseName,
    emissionValue, ...) keep exists(). Verified by grep audit + g++ -fsyntax-only
    on all storage headers (boost/pugixml stubbed; full build needs
    DART_DEPS_PREFIX, unavailable in a fresh sandbox).
63. TRANSFER-MODE DOC UPDATE (this session): `cat` tool output is now the
    DEFAULT patch-transfer mode (verified error-free on the item-62 delivery:
    8 chunks / 728 lines, all per-chunk sha256 + full-patch sha256 + post-am
    tree 18fe090d...9fa48 matched receiver-side). Chat code-block
    transcription of patch content is the FALLBACK only -- that is the mode in
    which pitfall modes (a)-(h) were observed. sha256 (per-chunk + full +
    post-am tree) remains the only gate in every mode. Updated consistently in
    docs/pitfalls.md (new "Transfer mode" section, (a)-(h) kept as fallback
    documentation), CONTEXT.md checklist items 4 and 9, and
    docs/transfer-protocol.md of the AICommunications repo (same wording).
64. writeTransmittance rtm/accelEngine REMOVAL (this session): genDTO.
    radiativeTransferMethod is always 0 (FLUXTRACKING; the only nonzero
    assignments are commented out in Phase.cpp) and both call sites passed a
    hardcoded accelEngine=2, so the rtm/accelEngine parameters of
    FoliarComputation::writeTransmittance were dropped and all
    accelEngine!=2 / rtm>0 branches cut (they guarded the dead non-mc files
    _ScatteringFunction / _fluorescence / _ThermalHotSpot / _SpecularFunction_mc,
    which are never referenced by a luxCore key). The duplicate second
    writeTransmittance call in VegetationMaterialWriter::treat() is removed.
    The open-failure check now tests only the _ScatteringFunction_mc stream.
    Left for later items: dead file paths/params (pathPhaseDiff non-mc,
    pathPhaseSpec, pathPhaseHotSpot, pathFluorescence non-mc), the hotspot
    computation, and the remaining N+1 solar-slot accesses in live code.
65. DEAD FOLIAAR OUTPUT FILES REMOVED + NAMES COMPOSED ONCE (this session):
    files with no luxCore key are dead: _SpecularFunction, _SpecularFunction_mc,
    _ThermalHotSpot, non-mc _ScatteringFunction and _fluorescence. Removed their
    path variables, streams and write blocks; writeTransmittance now takes only
    the 3 live paths (transmittance, scattering _mc, fluorescence _mc) and no
    longer takes fTFoliar/listDirections/isSpecular. The stray '}' left by item
    64 in writeTransmittance is gone with the rewrite. computeFoliarHotSpot-
    DirectionalFactor, _hotSpotFactor and its accessors are deleted (the
    _ThermalHotSpot file was their only consumer; FoliarModel::hotSpotFactor
    written to simulation.properties is a different, live value). In
    VegetationMaterialWriter::treat() the 3 live file names are composed once and
    shared by writeTransmittance and the luxCore keys. N+1 solar-slot accesses
    in live code remain for the next item.
66. SOLAR-SLOT (N+1) REMOVAL IN FOLIAR CODE (this session): v6 matrices are
    N x N (no sun row/col; the sun is interpolated in LuxCore), so all legacy
    "+1" accesses were removed: fluorescence matrix stride N+1 -> N
    (FoliarComputation.cpp, 6 sites + hpp comment), precomputeFoliarNormali-
    sation and computeFoliarCosinePsi loops/resize to N, computeFRFoliarSpe-
    cularForModelIndex loop to listDirections.size(), writeTransmittance loops
    to < N and N-double rows, FoliarModel::_transmTransfertFunctionVector
    resize to N. Dead monteCarloCheck>0 blocks cut (monteCarloCheck ==
    radiativeTransferMethod == 0 always): they held the last
    _precomputedCosinePsiSaVector[N] / outputDirection==N accesses.
    computeClumpingIndex lost its dead sunDirection ternary and parameter.
67. BOOST→STD MIGRATION COMPLETE FOR COMPILED CODE (WP0-WP7, this session
    series; owner compiles+runs each step, gcc14, C++20):
    WP0 dead pre-C++11 boost fallback blocks removed (16 files);
    WP1 boost::optional→std::optional (+is_initialized→has_value,
    get_ptr→std::addressof); WP2 lexical_cast/algorithm-string→std
    (dartToString/dartReplaceAll/dartSplit/dartReplaceLast helpers in DartEnv.h,
    C++20 starts_with/ends_with) + WP2-fix for a missed replace_last;
    WP3 boost::filesystem→std::filesystem; WP4 boost thread/mutex/condvar/
    thread_group/bind/ref→std (vector<thread>+emplace_back, sleep_for(chrono));
    WP5 boost::gregorian→std::chrono::year_month_day (+WP5-fix: sys_days-based
    julian day, explicit casts, <algorithm> includes for gcc14); WP6 ublas→
    Matrix4 struct (owner later namespaced it to avoid a collision with
    libDartGeometry's Matrix4 and fixed ctor calls); WP7 CMake: Boost header-only
    (uuid), no compiled Boost libs in the prefix anymore. Only boost::uuid
    remains in compiled code. Deferred: NetCDF-gated DartNetcdfFile.hpp
    (boost::format) and uncompiled librairieDart files.
68. SANDBOX COMPILATION ACHIEVED + CMAKE DEPENDENCY CLEANUP (this session):
    the Boost->std migration removed the main roadblock -- the compiled code
    now needs only boost::uuid (header-only), pugixml, SQLite3 and SOCI
    (core+sqlite3). Verified by transitive-include closure over the 67 files
    actually built by the active CMakeLists: no yaml-cpp, no NetCDF
    (DART_WITH_NETCDF=OFF), no other Boost. CMake edits: top level drops
    find_package(yaml-cpp) and adds find_package(Threads) (std::thread is
    used; Threads::Threads linked PUBLIC on dart_base); libDartBase and
    libDartEnv lose their stray Boost::boost links; dart_core loses
    Boost::boost; phase links SOCI::Core/SOCI::SQLite3/SQLite::SQLite3
    explicitly. Full sandbox build verified (gcc 14.2, cmake 3.31.6):
    prefix recipe in CONTEXT.md (Boost 1.84 release tarball headers,
    sqlite amalgamation 3.45.1, pugixml 1.14, SOCI master=4.2.0 with fmt
    10.2.1 + sqlite amalgamation dropped into 3rdparty/); configure+build
    -j8 clean in ~1 min, phase executable links only system libs.
    Network note: git clone/gh are blocked (403) but codeload.github.com,
    github.com, archives.boost.io and sqlite.org are downloadable with
    curl -- the old "curl does NOT work" note is outdated.
