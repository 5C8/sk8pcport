// (c) Electronic Arts. All Rights Reserved.

/// \file
/// World painter palette source of the game's util\worldpainter code.
///
/// The PDB names it in the file list of the utility_lib.obj bulk-build unit, but no function, line record,
/// __FILE__ string or initializer of the binary comes from it: it holds the data the PDB gives that unit
/// without a source line (the layer type constants, the region data and the palette's table of contents).

#include "worldpainterpalette.h"

// No PDB source line; formerly in the generator's copy of the unit file (utility_lib.cpp).
namespace WorldPainter {
namespace LayerType {

/// A layer type the PDB keeps only through its four constants (static members, as their symbols
/// ?ms_...@TestNewLayerType@LayerType@WorldPainter@@2... show), so worldpainterpalette.h does not
/// declare it.
struct TestNewLayerType
{
    static const __int64 ms_iLayerTypeGuid;
    static const int ms_iGridSize;
    static const int ms_iQuadSizeDepth;
    static const float ms_fGridElementWidth;
};

// The layer types' constants: GUID, grid size, quad tree depth (log2 of the grid size) and grid
// cell width.
const __int64 TestLayerType::ms_iLayerTypeGuid = 65243074;
const int TestLayerType::ms_iGridSize = 64;
const int TestLayerType::ms_iQuadSizeDepth = 6;
const float TestLayerType::ms_fGridElementWidth = 2.0f;
const int AnotherTestLayerType::ms_iGridSize = 128;
const __int64 AnotherTestLayerType::ms_iLayerTypeGuid = 4360210370;
const int AnotherTestLayerType::ms_iQuadSizeDepth = 7;
const float AnotherTestLayerType::ms_fGridElementWidth = 1.0f;
const __int64 NPC_Census::ms_iLayerTypeGuid = 8655177666;
const int NPC_Census::ms_iGridSize = 128;
const int NPC_Census::ms_iQuadSizeDepth = 7;
const float NPC_Census::ms_fGridElementWidth = 1.0f;
const int NPC_ClassProbabilities::ms_iGridSize = 128;
const __int64 NPC_ClassProbabilities::ms_iLayerTypeGuid = 12950144962;
const int NPC_ClassProbabilities::ms_iQuadSizeDepth = 7;
const float NPC_ClassProbabilities::ms_fGridElementWidth = 1.0f;
const __int64 Vehicle_ClassProbabilities::ms_iLayerTypeGuid = 17245112258;
const int Vehicle_ClassProbabilities::ms_iGridSize = 128;
const int Vehicle_ClassProbabilities::ms_iQuadSizeDepth = 7;
const float Vehicle_ClassProbabilities::ms_fGridElementWidth = 1.0f;
const int Vehicle_Census::ms_iGridSize = 64;
const __int64 Vehicle_Census::ms_iLayerTypeGuid = 21540079554;
const int Vehicle_Census::ms_iQuadSizeDepth = 6;
const float Vehicle_Census::ms_fGridElementWidth = 2.0f;
const __int64 SecurityGuardAreas::ms_iLayerTypeGuid = 25835046850;
const int SecurityGuardAreas::ms_iGridSize = 64;
const int SecurityGuardAreas::ms_iQuadSizeDepth = 6;
const float SecurityGuardAreas::ms_fGridElementWidth = 2.0f;
const int TempTestLayerType::ms_iGridSize = 64;
const __int64 TempTestLayerType::ms_iLayerTypeGuid = 30130014146;
const int TempTestLayerType::ms_iQuadSizeDepth = 6;
const float TempTestLayerType::ms_fGridElementWidth = 2.0f;
const __int64 LastTempLayerType::ms_iLayerTypeGuid = 34424981442;
const int LastTempLayerType::ms_iGridSize = 64;
const int LastTempLayerType::ms_iQuadSizeDepth = 6;
const float LastTempLayerType::ms_fGridElementWidth = 2.0f;
const int TestNewLayerType::ms_iGridSize = 64;
const __int64 TestNewLayerType::ms_iLayerTypeGuid = 38719948738;
const int TestNewLayerType::ms_iQuadSizeDepth = 6;
const float TestNewLayerType::ms_fGridElementWidth = 2.0f;
const __int64 AnotherTestAgain::ms_iLayerTypeGuid = 43014916034;
const int AnotherTestAgain::ms_iGridSize = 64;
const int AnotherTestAgain::ms_iQuadSizeDepth = 6;
const float AnotherTestAgain::ms_fGridElementWidth = 2.0f;
const int OneTestAgain::ms_iGridSize = 64;
const __int64 OneTestAgain::ms_iLayerTypeGuid = 47309883330;
const int OneTestAgain::ms_iQuadSizeDepth = 6;
const float OneTestAgain::ms_fGridElementWidth = 2.0f;
const __int64 Test1::ms_iLayerTypeGuid = 51604850626;
const int Test1::ms_iGridSize = 64;
const int Test1::ms_iQuadSizeDepth = 6;
const float Test1::ms_fGridElementWidth = 2.0f;
const int Districts::ms_iGridSize = 64;
const __int64 Districts::ms_iLayerTypeGuid = 55899817922;
const int Districts::ms_iQuadSizeDepth = 6;
const float Districts::ms_fGridElementWidth = 2.0f;
const __int64 FE_LocationTriggers::ms_iLayerTypeGuid = 60194785218;
const int FE_LocationTriggers::ms_iGridSize = 64;
const int FE_LocationTriggers::ms_iQuadSizeDepth = 6;
const float FE_LocationTriggers::ms_fGridElementWidth = 2.0f;
const int Audio_Ambience::ms_iGridSize = 64;
const __int64 Audio_Ambience::ms_iLayerTypeGuid = 64489752514;
const int Audio_Ambience::ms_iQuadSizeDepth = 6;
const float Audio_Ambience::ms_fGridElementWidth = 2.0f;
const __int64 Audio_Emitters::ms_iLayerTypeGuid = 68784719810;
const int Audio_Emitters::ms_iGridSize = 64;
const int Audio_Emitters::ms_iQuadSizeDepth = 6;
const float Audio_Emitters::ms_fGridElementWidth = 2.0f;
const int ChallengeZone_Races::ms_iGridSize = 32;
const __int64 ChallengeZone_Races::ms_iLayerTypeGuid = 73079687106;
const int ChallengeZone_Races::ms_iQuadSizeDepth = 5;
const float ChallengeZone_Races::ms_fGridElementWidth = 4.0f;
const __int64 Audio_Reverb::ms_iLayerTypeGuid = 77374654402;
const int Audio_Reverb::ms_iGridSize = 8;
const int Audio_Reverb::ms_iQuadSizeDepth = 3;
const float Audio_Reverb::ms_fGridElementWidth = 16.0f;
const int ColourCube::ms_iGridSize = 64;
const __int64 ColourCube::ms_iLayerTypeGuid = 81669621698;
const int ColourCube::ms_iQuadSizeDepth = 6;
const float ColourCube::ms_fGridElementWidth = 2.0f;

} // namespace LayerType
} // namespace WorldPainter

// The region data the palette points at: one object per region, named s_<region>_<GUID>_Data.
static WorldPainter::LayerType::TestLayerType s_TestGreen_0x0000000103e387c0_Data = { 4360210368, 3 };
static WorldPainter::LayerType::TestLayerType s_TestRed_0x0000000203e387c0_Data = { 8655177664, 0 };
static WorldPainter::LayerType::AnotherTestLayerType s_test_high_density_peds_census_0x0000002303e387c0_Data = { 150389098432, "", { 0.0f } };
static WorldPainter::LayerType::AnotherTestLayerType s_test_med_density_peds_census_0x0000002403e387c0_Data = { 154684065728, "", { 0.0f } };
static WorldPainter::LayerType::AnotherTestLayerType s_test_low_density_peds_census_0x0000002503e387c0_Data = { 158979033024, "", { 0.0f } };
static WorldPainter::LayerType::AnotherTestLayerType s_test_zero_peds_census_0x0000002603e387c0_Data = { 163274000320, "", { 0.0f } };
static WorldPainter::LayerType::NPC_Census s_district_financial01_peds_census_0x0000000503e387c0_Data = { 21540079552 };
static WorldPainter::LayerType::NPC_Census s_district_outskirts01_peds_census_0x0000001a03e387c0_Data = { 111734392768 };
static WorldPainter::LayerType::NPC_Census s_district_oldtown01_peds_census_0x0000001c03e387c0_Data = { 120324327360 };
static WorldPainter::LayerType::NPC_Census s_district_suburbs01_peds_census_0x0000001e03e387c0_Data = { 128914261952 };
static WorldPainter::LayerType::NPC_Census s_district_urbanres01_peds_census_0x0000002003e387c0_Data = { 137504196544 };
static WorldPainter::LayerType::NPC_Census s_area_financial_library_peds_census_0x0000002203e387c0_Data = { 146094131136 };
static WorldPainter::LayerType::NPC_Census s_no_peds_0x0000009103e387c0_Data = { 622835500992 };
static WorldPainter::LayerType::NPC_Census s_district_park01_peds_census_0x0000009803e387c0_Data = { 652900272064 };
static WorldPainter::LayerType::NPC_ClassProbabilities s_district_financial01_peds_0x0000000703e387c0_Data = { 30130014144 };
static WorldPainter::LayerType::NPC_ClassProbabilities s_district_outskirts01_peds_0x0000000a03e387c0_Data = { 43014916032 };
static WorldPainter::LayerType::NPC_ClassProbabilities s_district_oldtown01_peds_0x0000000b03e387c0_Data = { 47309883328 };
static WorldPainter::LayerType::NPC_ClassProbabilities s_district_suburbs01_peds_0x0000000c03e387c0_Data = { 51604850624 };
static WorldPainter::LayerType::NPC_ClassProbabilities s_district_urbanres01_peds_0x0000000d03e387c0_Data = { 55899817920 };
static WorldPainter::LayerType::Vehicle_ClassProbabilities s_district_financial01_vehicles_0x0000000e03e387c0_Data = { 60194785216 };
static WorldPainter::LayerType::Vehicle_ClassProbabilities s_district_outskirts01_vehicles_0x0000001103e387c0_Data = { 73079687104 };
static WorldPainter::LayerType::Vehicle_ClassProbabilities s_district_oldtown01_vehicles_0x0000001203e387c0_Data = { 77374654400 };
static WorldPainter::LayerType::Vehicle_ClassProbabilities s_district_suburbs01_vehicles_0x0000001303e387c0_Data = { 81669621696 };
static WorldPainter::LayerType::Vehicle_ClassProbabilities s_district_urbanres01_vehicles_0x0000001403e387c0_Data = { 85964588992 };
static WorldPainter::LayerType::Vehicle_ClassProbabilities s_area_financial_mainroad_vehicles_0x0000008e03e387c0_Data = { 609950599104 };
static WorldPainter::LayerType::Vehicle_ClassProbabilities s_area_suburbs_shingo_route_0x0000009503e387c0_Data = { 640015370176 };
static WorldPainter::LayerType::Vehicle_Census s_district_financial01_vehicles_census_0x0000001503e387c0_Data = { 90259556288 };
static WorldPainter::LayerType::Vehicle_Census s_district_outskirts01_vehicles_census_0x0000001b03e387c0_Data = { 116029360064 };
static WorldPainter::LayerType::Vehicle_Census s_district_oldtown01_vehicles_census_0x0000001d03e387c0_Data = { 124619294656 };
static WorldPainter::LayerType::Vehicle_Census s_district_suburbs01_vehicles_census_0x0000001f03e387c0_Data = { 133209229248 };
static WorldPainter::LayerType::Vehicle_Census s_district_urbanres01_vehicles_census_0x0000002103e387c0_Data = { 141799163840 };
static WorldPainter::LayerType::SecurityGuardAreas s_NoSkateZone_Area_0x0000002703e387c0_Data = { 167568967616 };
static WorldPainter::LayerType::SecurityGuardAreas s_NoSkateZone_Buffer_0x0000003003e387c0_Data = { 206223673280 };
static WorldPainter::LayerType::SecurityGuardAreas s_HighAlert_Area_0x0000009303e387c0_Data = { 631425435584 };
static WorldPainter::LayerType::SecurityGuardAreas s_HighAlert_Buffer_0x0000009403e387c0_Data = { 635720402880 };
static WorldPainter::LayerType::TempTestLayerType s_LastRed_0x0000002803e387c0_Data = { 171863934912, 0 };
static WorldPainter::LayerType::LastTempLayerType s_LastBlue_0x0000002903e387c0_Data = { 176158902208, 0 };
static WorldPainter::LayerType::AnotherTestAgain s_AnotherRed_0x0000002a03e387c0_Data = { 180453869504 };
static WorldPainter::LayerType::OneTestAgain s_OneRed_0x0000002b03e387c0_Data = { 184748836800 };
static WorldPainter::LayerType::Test1 s_Test1Red_0x0000002c03e387c0_Data = { 189043804096 };
static WorldPainter::LayerType::Districts s_district_financial_0x0000002d03e387c0_Data = { 193338771392 };
static WorldPainter::LayerType::Districts s_district_suburbs_0x0000002e03e387c0_Data = { 197633738688 };
static WorldPainter::LayerType::Districts s_district_oldtown_0x0000003303e387c0_Data = { 219108575168 };
static WorldPainter::LayerType::Districts s_district_urbanres_0x0000003503e387c0_Data = { 227698509760 };
static WorldPainter::LayerType::Districts s_district_xgames_0x0000008f03e387c0_Data = { 614245566400 };
static WorldPainter::LayerType::Districts s_district_planb_0x0000009003e387c0_Data = { 618540533696 };
static WorldPainter::LayerType::FE_LocationTriggers s_SkateShop_0x0000002f03e387c0_Data = { 201928705984 };
static WorldPainter::LayerType::Audio_Ambience s_art_gallery_0x0000005203e387c0_Data = { 352252561344 };
static WorldPainter::LayerType::Audio_Ambience s_finance_downtown_0x0000005303e387c0_Data = { 356547528640 };
static WorldPainter::LayerType::Audio_Ambience s_finance_downtown_alt_0x0000005403e387c0_Data = { 360842495936 };
static WorldPainter::LayerType::Audio_Ambience s_finance_riverbay_0x0000005503e387c0_Data = { 365137463232 };
static WorldPainter::LayerType::Audio_Ambience s_finance_riverbay_alt_0x0000005603e387c0_Data = { 369432430528 };
static WorldPainter::LayerType::Audio_Ambience s_finance_waterfront_0x0000005703e387c0_Data = { 373727397824 };
static WorldPainter::LayerType::Audio_Ambience s_finance_waterfront_alt_0x0000005803e387c0_Data = { 378022365120 };
static WorldPainter::LayerType::Audio_Ambience s_oldtown_industrial_0x0000005903e387c0_Data = { 382317332416 };
static WorldPainter::LayerType::Audio_Ambience s_oldtown_industrial_alt_0x0000005a03e387c0_Data = { 386612299712 };
static WorldPainter::LayerType::Audio_Ambience s_oldtown_waterfront_0x0000005b03e387c0_Data = { 390907267008 };
static WorldPainter::LayerType::Audio_Ambience s_oldtown_waterfront_alt_0x0000005c03e387c0_Data = { 395202234304 };
static WorldPainter::LayerType::Audio_Ambience s_outskirts_1_0x0000005d03e387c0_Data = { 399497201600 };
static WorldPainter::LayerType::Audio_Ambience s_outskirts_1_alt_0x0000005e03e387c0_Data = { 403792168896 };
static WorldPainter::LayerType::Audio_Ambience s_outskirts_2_0x0000005f03e387c0_Data = { 408087136192 };
static WorldPainter::LayerType::Audio_Ambience s_outskirts_2_alt_0x0000006003e387c0_Data = { 412382103488 };
static WorldPainter::LayerType::Audio_Ambience s_suburbs_1_0x0000006103e387c0_Data = { 416677070784 };
static WorldPainter::LayerType::Audio_Ambience s_suburbs_1_alt_0x0000006203e387c0_Data = { 420972038080 };
static WorldPainter::LayerType::Audio_Ambience s_suburbs_2_0x0000006303e387c0_Data = { 425267005376 };
static WorldPainter::LayerType::Audio_Ambience s_suburbs_2_alt_0x0000006403e387c0_Data = { 429561972672 };
static WorldPainter::LayerType::Audio_Ambience s_urbres_main_0x0000006503e387c0_Data = { 433856939968 };
static WorldPainter::LayerType::Audio_Ambience s_urbres_main_alt_0x0000006603e387c0_Data = { 438151907264 };
static WorldPainter::LayerType::Audio_Ambience s_urbres_skids_0x0000006703e387c0_Data = { 442446874560 };
static WorldPainter::LayerType::Audio_Ambience s_urbres_skids_alt_0x0000006803e387c0_Data = { 446741841856 };
static WorldPainter::LayerType::Audio_Ambience s_warehouse_clean_0x0000006903e387c0_Data = { 451036809152 };
static WorldPainter::LayerType::Audio_Ambience s_warehouse_clean_alt_0x0000006a03e387c0_Data = { 455331776448 };
static WorldPainter::LayerType::Audio_Ambience s_warehouse_ratty_0x0000006b03e387c0_Data = { 459626743744 };
static WorldPainter::LayerType::Audio_Ambience s_warehouse_ratty_alt_0x0000006c03e387c0_Data = { 463921711040 };
static WorldPainter::LayerType::Audio_Emitters s_old_town_0x0000003103e387c0_Data = { 210518640576 };
static WorldPainter::LayerType::Audio_Emitters s_urban_res_0x0000003203e387c0_Data = { 214813607872 };
static WorldPainter::LayerType::Audio_Emitters s_entertainment_0x0000003603e387c0_Data = { 231993477056 };
static WorldPainter::LayerType::Audio_Emitters s_entertainment_waterfront_0x0000003703e387c0_Data = { 236288444352 };
static WorldPainter::LayerType::Audio_Emitters s_finacial_0x0000003803e387c0_Data = { 240583411648 };
static WorldPainter::LayerType::Audio_Emitters s_financial_0x0000003903e387c0_Data = { 244878378944 };
static WorldPainter::LayerType::Audio_Emitters s_financial_alley_0x0000003a03e387c0_Data = { 249173346240 };
static WorldPainter::LayerType::Audio_Emitters s_financial_collisium_0x0000003b03e387c0_Data = { 253468313536 };
static WorldPainter::LayerType::Audio_Emitters s_financial_entertainment_0x0000003c03e387c0_Data = { 257763280832 };
static WorldPainter::LayerType::Audio_Emitters s_financial_library_ext_0x0000003d03e387c0_Data = { 262058248128 };
static WorldPainter::LayerType::Audio_Emitters s_financial_library_int_0x0000003e03e387c0_Data = { 266353215424 };
static WorldPainter::LayerType::Audio_Emitters s_financial_parkade_0x0000003f03e387c0_Data = { 270648182720 };
static WorldPainter::LayerType::Audio_Emitters s_industrial_0x0000004003e387c0_Data = { 274943150016 };
static WorldPainter::LayerType::Audio_Emitters s_industrial_waterfront_0x0000004103e387c0_Data = { 279238117312 };
static WorldPainter::LayerType::Audio_Emitters s_megapark_0x0000004203e387c0_Data = { 283533084608 };
static WorldPainter::LayerType::Audio_Emitters s_old_town_financial_0x0000004303e387c0_Data = { 287828051904 };
static WorldPainter::LayerType::Audio_Emitters s_old_town_waterfront_0x0000004403e387c0_Data = { 292123019200 };
static WorldPainter::LayerType::Audio_Emitters s_oldtown_indust_0x0000004503e387c0_Data = { 296417986496 };
static WorldPainter::LayerType::Audio_Emitters s_spillway_0x0000004603e387c0_Data = { 300712953792 };
static WorldPainter::LayerType::Audio_Emitters s_spillway_waterfront_0x0000004703e387c0_Data = { 305007921088 };
static WorldPainter::LayerType::Audio_Emitters s_suburb_north_0x0000004803e387c0_Data = { 309302888384 };
static WorldPainter::LayerType::Audio_Emitters s_suburb_urbres_0x0000004903e387c0_Data = { 313597855680 };
static WorldPainter::LayerType::Audio_Emitters s_suburbs_0x0000004a03e387c0_Data = { 317892822976 };
static WorldPainter::LayerType::Audio_Emitters s_suburbs_parkade_0x0000004b03e387c0_Data = { 322187790272 };
static WorldPainter::LayerType::Audio_Emitters s_subway_0x0000004c03e387c0_Data = { 326482757568 };
static WorldPainter::LayerType::Audio_Emitters s_subway_hallway_0x0000004d03e387c0_Data = { 330777724864 };
static WorldPainter::LayerType::Audio_Emitters s_urb_artgal_0x0000004e03e387c0_Data = { 335072692160 };
static WorldPainter::LayerType::Audio_Emitters s_urb_tunnel_0x0000004f03e387c0_Data = { 339367659456 };
static WorldPainter::LayerType::Audio_Emitters s_urbres_north_0x0000005003e387c0_Data = { 343662626752 };
static WorldPainter::LayerType::Audio_Emitters s_urbres_oldtown_0x0000005103e387c0_Data = { 347957594048 };
static WorldPainter::LayerType::ChallengeZone_Races s_ah_u4_deathrace01_test_0x0000006d03e387c0_Data = { 468216678336 };
static WorldPainter::LayerType::ChallengeZone_Races s_ah_p1_deathrace04_0x0000008d03e387c0_Data = { 605655631808 };
static WorldPainter::LayerType::ChallengeZone_Races s_ah_a1_deathrace04_0x0000009203e387c0_Data = { 627130468288 };
static WorldPainter::LayerType::Audio_Reverb s_reverb01_0x0000006f03e387c0_Data = { 476806612928 };
static WorldPainter::LayerType::Audio_Reverb s_reverb02_0x0000007003e387c0_Data = { 481101580224 };
static WorldPainter::LayerType::Audio_Reverb s_reverb03_0x0000007103e387c0_Data = { 485396547520 };
static WorldPainter::LayerType::Audio_Reverb s_reverb04_0x0000007203e387c0_Data = { 489691514816 };
static WorldPainter::LayerType::Audio_Reverb s_reverb05_0x0000007303e387c0_Data = { 493986482112 };
static WorldPainter::LayerType::Audio_Reverb s_reverb06_0x0000007403e387c0_Data = { 498281449408 };
static WorldPainter::LayerType::Audio_Reverb s_reverb07_0x0000007503e387c0_Data = { 502576416704 };
static WorldPainter::LayerType::Audio_Reverb s_reverb08_0x0000007603e387c0_Data = { 506871384000 };
static WorldPainter::LayerType::Audio_Reverb s_reverb09_0x0000007703e387c0_Data = { 511166351296 };
static WorldPainter::LayerType::Audio_Reverb s_reverb10_0x0000007803e387c0_Data = { 515461318592 };
static WorldPainter::LayerType::Audio_Reverb s_reverb11_0x0000007903e387c0_Data = { 519756285888 };
static WorldPainter::LayerType::Audio_Reverb s_reverb12_0x0000007a03e387c0_Data = { 524051253184 };
static WorldPainter::LayerType::Audio_Reverb s_reverb13_0x0000007b03e387c0_Data = { 528346220480 };
static WorldPainter::LayerType::Audio_Reverb s_reverb14_0x0000007c03e387c0_Data = { 532641187776 };
static WorldPainter::LayerType::Audio_Reverb s_reverb15_0x0000007d03e387c0_Data = { 536936155072 };
static WorldPainter::LayerType::Audio_Reverb s_reverb16_0x0000007e03e387c0_Data = { 541231122368 };
static WorldPainter::LayerType::Audio_Reverb s_reverb17_0x0000007f03e387c0_Data = { 545526089664 };
static WorldPainter::LayerType::Audio_Reverb s_reverb18_0x0000008003e387c0_Data = { 549821056960 };
static WorldPainter::LayerType::Audio_Reverb s_reverb19_0x0000008103e387c0_Data = { 554116024256 };
static WorldPainter::LayerType::Audio_Reverb s_reverb20_0x0000008203e387c0_Data = { 558410991552 };
static WorldPainter::LayerType::Audio_Reverb s_reverb21_0x0000008303e387c0_Data = { 562705958848 };
static WorldPainter::LayerType::Audio_Reverb s_reverb22_0x0000008403e387c0_Data = { 567000926144 };
static WorldPainter::LayerType::Audio_Reverb s_reverb23_0x0000008503e387c0_Data = { 571295893440 };
static WorldPainter::LayerType::Audio_Reverb s_reverb24_0x0000008603e387c0_Data = { 575590860736 };
static WorldPainter::LayerType::ColourCube s_cc_financial_0x0000008703e387c0_Data = { 579885828032 };
static WorldPainter::LayerType::ColourCube s_cc_suburbs_0x0000008803e387c0_Data = { 584180795328 };
static WorldPainter::LayerType::ColourCube s_cc_oldtown_0x0000008903e387c0_Data = { 588475762624 };
static WorldPainter::LayerType::ColourCube s_cc_park_0x0000008a03e387c0_Data = { 592770729920 };
static WorldPainter::LayerType::ColourCube s_cc_urbanrez_0x0000008b03e387c0_Data = { 597065697216 };
static WorldPainter::LayerType::ColourCube s_cc_danny_0x0000008c03e387c0_Data = { 601360664512 };
static WorldPainter::LayerType::ColourCube s_cc_xgames_0x0000009603e387c0_Data = { 644310337472 };
static WorldPainter::LayerType::ColourCube s_cc_planb_0x0000009703e387c0_Data = { 648605304768 };
static WorldPainter::LayerType::ColourCube s_cc_outskirts_0x0000009903e387c0_Data = { 657195239360 };

namespace WorldPainter {
namespace Palette {

/// The palette's table of contents: name, GUID and data of every region. External const in the
/// binary (?kaTOC@Palette@WorldPainter@@3QBUTOC@12@B, 0x8224C620), hence extern.
extern const TOC kaTOC[140] = {
    { "TestGreen", 4360210368, &s_TestGreen_0x0000000103e387c0_Data },
    { "TestRed", 8655177664, &s_TestRed_0x0000000203e387c0_Data },
    { "test_high_density_peds_census", 150389098432, &s_test_high_density_peds_census_0x0000002303e387c0_Data },
    { "test_med_density_peds_census", 154684065728, &s_test_med_density_peds_census_0x0000002403e387c0_Data },
    { "test_low_density_peds_census", 158979033024, &s_test_low_density_peds_census_0x0000002503e387c0_Data },
    { "test_zero_peds_census", 163274000320, &s_test_zero_peds_census_0x0000002603e387c0_Data },
    { "district_financial01_peds_census", 21540079552, &s_district_financial01_peds_census_0x0000000503e387c0_Data },
    { "district_outskirts01_peds_census", 111734392768, &s_district_outskirts01_peds_census_0x0000001a03e387c0_Data },
    { "district_oldtown01_peds_census", 120324327360, &s_district_oldtown01_peds_census_0x0000001c03e387c0_Data },
    { "district_suburbs01_peds_census", 128914261952, &s_district_suburbs01_peds_census_0x0000001e03e387c0_Data },
    { "district_urbanres01_peds_census", 137504196544, &s_district_urbanres01_peds_census_0x0000002003e387c0_Data },
    { "area_financial_library_peds_census", 146094131136, &s_area_financial_library_peds_census_0x0000002203e387c0_Data },
    { "no_peds", 622835500992, &s_no_peds_0x0000009103e387c0_Data },
    { "district_park01_peds_census", 652900272064, &s_district_park01_peds_census_0x0000009803e387c0_Data },
    { "district_financial01_peds", 30130014144, &s_district_financial01_peds_0x0000000703e387c0_Data },
    { "district_outskirts01_peds", 43014916032, &s_district_outskirts01_peds_0x0000000a03e387c0_Data },
    { "district_oldtown01_peds", 47309883328, &s_district_oldtown01_peds_0x0000000b03e387c0_Data },
    { "district_suburbs01_peds", 51604850624, &s_district_suburbs01_peds_0x0000000c03e387c0_Data },
    { "district_urbanres01_peds", 55899817920, &s_district_urbanres01_peds_0x0000000d03e387c0_Data },
    { "district_financial01_vehicles", 60194785216, &s_district_financial01_vehicles_0x0000000e03e387c0_Data },
    { "district_outskirts01_vehicles", 73079687104, &s_district_outskirts01_vehicles_0x0000001103e387c0_Data },
    { "district_oldtown01_vehicles", 77374654400, &s_district_oldtown01_vehicles_0x0000001203e387c0_Data },
    { "district_suburbs01_vehicles", 81669621696, &s_district_suburbs01_vehicles_0x0000001303e387c0_Data },
    { "district_urbanres01_vehicles", 85964588992, &s_district_urbanres01_vehicles_0x0000001403e387c0_Data },
    { "area_financial_mainroad_vehicles", 609950599104, &s_area_financial_mainroad_vehicles_0x0000008e03e387c0_Data },
    { "area_suburbs_shingo_route", 640015370176, &s_area_suburbs_shingo_route_0x0000009503e387c0_Data },
    { "district_financial01_vehicles_census", 90259556288, &s_district_financial01_vehicles_census_0x0000001503e387c0_Data },
    { "district_outskirts01_vehicles_census", 116029360064, &s_district_outskirts01_vehicles_census_0x0000001b03e387c0_Data },
    { "district_oldtown01_vehicles_census", 124619294656, &s_district_oldtown01_vehicles_census_0x0000001d03e387c0_Data },
    { "district_suburbs01_vehicles_census", 133209229248, &s_district_suburbs01_vehicles_census_0x0000001f03e387c0_Data },
    { "district_urbanres01_vehicles_census", 141799163840, &s_district_urbanres01_vehicles_census_0x0000002103e387c0_Data },
    { "NoSkateZone_Area", 167568967616, &s_NoSkateZone_Area_0x0000002703e387c0_Data },
    { "NoSkateZone_Buffer", 206223673280, &s_NoSkateZone_Buffer_0x0000003003e387c0_Data },
    { "HighAlert_Area", 631425435584, &s_HighAlert_Area_0x0000009303e387c0_Data },
    { "HighAlert_Buffer", 635720402880, &s_HighAlert_Buffer_0x0000009403e387c0_Data },
    { "LastRed", 171863934912, &s_LastRed_0x0000002803e387c0_Data },
    { "LastBlue", 176158902208, &s_LastBlue_0x0000002903e387c0_Data },
    { "AnotherRed", 180453869504, &s_AnotherRed_0x0000002a03e387c0_Data },
    { "OneRed", 184748836800, &s_OneRed_0x0000002b03e387c0_Data },
    { "Test1Red", 189043804096, &s_Test1Red_0x0000002c03e387c0_Data },
    { "district_financial", 193338771392, &s_district_financial_0x0000002d03e387c0_Data },
    { "district_suburbs", 197633738688, &s_district_suburbs_0x0000002e03e387c0_Data },
    { "district_oldtown", 219108575168, &s_district_oldtown_0x0000003303e387c0_Data },
    { "district_urbanres", 227698509760, &s_district_urbanres_0x0000003503e387c0_Data },
    { "district_xgames", 614245566400, &s_district_xgames_0x0000008f03e387c0_Data },
    { "district_planb", 618540533696, &s_district_planb_0x0000009003e387c0_Data },
    { "SkateShop", 201928705984, &s_SkateShop_0x0000002f03e387c0_Data },
    { "art_gallery", 352252561344, &s_art_gallery_0x0000005203e387c0_Data },
    { "finance_downtown", 356547528640, &s_finance_downtown_0x0000005303e387c0_Data },
    { "finance_downtown_alt", 360842495936, &s_finance_downtown_alt_0x0000005403e387c0_Data },
    { "finance_riverbay", 365137463232, &s_finance_riverbay_0x0000005503e387c0_Data },
    { "finance_riverbay_alt", 369432430528, &s_finance_riverbay_alt_0x0000005603e387c0_Data },
    { "finance_waterfront", 373727397824, &s_finance_waterfront_0x0000005703e387c0_Data },
    { "finance_waterfront_alt", 378022365120, &s_finance_waterfront_alt_0x0000005803e387c0_Data },
    { "oldtown_industrial", 382317332416, &s_oldtown_industrial_0x0000005903e387c0_Data },
    { "oldtown_industrial_alt", 386612299712, &s_oldtown_industrial_alt_0x0000005a03e387c0_Data },
    { "oldtown_waterfront", 390907267008, &s_oldtown_waterfront_0x0000005b03e387c0_Data },
    { "oldtown_waterfront_alt", 395202234304, &s_oldtown_waterfront_alt_0x0000005c03e387c0_Data },
    { "outskirts_1", 399497201600, &s_outskirts_1_0x0000005d03e387c0_Data },
    { "outskirts_1_alt", 403792168896, &s_outskirts_1_alt_0x0000005e03e387c0_Data },
    { "outskirts_2", 408087136192, &s_outskirts_2_0x0000005f03e387c0_Data },
    { "outskirts_2_alt", 412382103488, &s_outskirts_2_alt_0x0000006003e387c0_Data },
    { "suburbs_1", 416677070784, &s_suburbs_1_0x0000006103e387c0_Data },
    { "suburbs_1_alt", 420972038080, &s_suburbs_1_alt_0x0000006203e387c0_Data },
    { "suburbs_2", 425267005376, &s_suburbs_2_0x0000006303e387c0_Data },
    { "suburbs_2_alt", 429561972672, &s_suburbs_2_alt_0x0000006403e387c0_Data },
    { "urbres_main", 433856939968, &s_urbres_main_0x0000006503e387c0_Data },
    { "urbres_main_alt", 438151907264, &s_urbres_main_alt_0x0000006603e387c0_Data },
    { "urbres_skids", 442446874560, &s_urbres_skids_0x0000006703e387c0_Data },
    { "urbres_skids_alt", 446741841856, &s_urbres_skids_alt_0x0000006803e387c0_Data },
    { "warehouse_clean", 451036809152, &s_warehouse_clean_0x0000006903e387c0_Data },
    { "warehouse_clean_alt", 455331776448, &s_warehouse_clean_alt_0x0000006a03e387c0_Data },
    { "warehouse_ratty", 459626743744, &s_warehouse_ratty_0x0000006b03e387c0_Data },
    { "warehouse_ratty_alt", 463921711040, &s_warehouse_ratty_alt_0x0000006c03e387c0_Data },
    { "old_town", 210518640576, &s_old_town_0x0000003103e387c0_Data },
    { "urban_res", 214813607872, &s_urban_res_0x0000003203e387c0_Data },
    { "entertainment", 231993477056, &s_entertainment_0x0000003603e387c0_Data },
    { "entertainment_waterfront", 236288444352, &s_entertainment_waterfront_0x0000003703e387c0_Data },
    { "finacial", 240583411648, &s_finacial_0x0000003803e387c0_Data },
    { "financial", 244878378944, &s_financial_0x0000003903e387c0_Data },
    { "financial_alley", 249173346240, &s_financial_alley_0x0000003a03e387c0_Data },
    { "financial_collisium", 253468313536, &s_financial_collisium_0x0000003b03e387c0_Data },
    { "financial_entertainment", 257763280832, &s_financial_entertainment_0x0000003c03e387c0_Data },
    { "financial_library_ext", 262058248128, &s_financial_library_ext_0x0000003d03e387c0_Data },
    { "financial_library_int", 266353215424, &s_financial_library_int_0x0000003e03e387c0_Data },
    { "financial_parkade", 270648182720, &s_financial_parkade_0x0000003f03e387c0_Data },
    { "industrial", 274943150016, &s_industrial_0x0000004003e387c0_Data },
    { "industrial_waterfront", 279238117312, &s_industrial_waterfront_0x0000004103e387c0_Data },
    { "megapark", 283533084608, &s_megapark_0x0000004203e387c0_Data },
    { "old_town_financial", 287828051904, &s_old_town_financial_0x0000004303e387c0_Data },
    { "old_town_waterfront", 292123019200, &s_old_town_waterfront_0x0000004403e387c0_Data },
    { "oldtown_indust", 296417986496, &s_oldtown_indust_0x0000004503e387c0_Data },
    { "spillway", 300712953792, &s_spillway_0x0000004603e387c0_Data },
    { "spillway_waterfront", 305007921088, &s_spillway_waterfront_0x0000004703e387c0_Data },
    { "suburb_north", 309302888384, &s_suburb_north_0x0000004803e387c0_Data },
    { "suburb_urbres", 313597855680, &s_suburb_urbres_0x0000004903e387c0_Data },
    { "suburbs", 317892822976, &s_suburbs_0x0000004a03e387c0_Data },
    { "suburbs_parkade", 322187790272, &s_suburbs_parkade_0x0000004b03e387c0_Data },
    { "subway", 326482757568, &s_subway_0x0000004c03e387c0_Data },
    { "subway_hallway", 330777724864, &s_subway_hallway_0x0000004d03e387c0_Data },
    { "urb_artgal", 335072692160, &s_urb_artgal_0x0000004e03e387c0_Data },
    { "urb_tunnel", 339367659456, &s_urb_tunnel_0x0000004f03e387c0_Data },
    { "urbres_north", 343662626752, &s_urbres_north_0x0000005003e387c0_Data },
    { "urbres_oldtown", 347957594048, &s_urbres_oldtown_0x0000005103e387c0_Data },
    { "ah_u4_deathrace01_test", 468216678336, &s_ah_u4_deathrace01_test_0x0000006d03e387c0_Data },
    { "ah_p1_deathrace04", 605655631808, &s_ah_p1_deathrace04_0x0000008d03e387c0_Data },
    { "ah_a1_deathrace04", 627130468288, &s_ah_a1_deathrace04_0x0000009203e387c0_Data },
    { "reverb01", 476806612928, &s_reverb01_0x0000006f03e387c0_Data },
    { "reverb02", 481101580224, &s_reverb02_0x0000007003e387c0_Data },
    { "reverb03", 485396547520, &s_reverb03_0x0000007103e387c0_Data },
    { "reverb04", 489691514816, &s_reverb04_0x0000007203e387c0_Data },
    { "reverb05", 493986482112, &s_reverb05_0x0000007303e387c0_Data },
    { "reverb06", 498281449408, &s_reverb06_0x0000007403e387c0_Data },
    { "reverb07", 502576416704, &s_reverb07_0x0000007503e387c0_Data },
    { "reverb08", 506871384000, &s_reverb08_0x0000007603e387c0_Data },
    { "reverb09", 511166351296, &s_reverb09_0x0000007703e387c0_Data },
    { "reverb10", 515461318592, &s_reverb10_0x0000007803e387c0_Data },
    { "reverb11", 519756285888, &s_reverb11_0x0000007903e387c0_Data },
    { "reverb12", 524051253184, &s_reverb12_0x0000007a03e387c0_Data },
    { "reverb13", 528346220480, &s_reverb13_0x0000007b03e387c0_Data },
    { "reverb14", 532641187776, &s_reverb14_0x0000007c03e387c0_Data },
    { "reverb15", 536936155072, &s_reverb15_0x0000007d03e387c0_Data },
    { "reverb16", 541231122368, &s_reverb16_0x0000007e03e387c0_Data },
    { "reverb17", 545526089664, &s_reverb17_0x0000007f03e387c0_Data },
    { "reverb18", 549821056960, &s_reverb18_0x0000008003e387c0_Data },
    { "reverb19", 554116024256, &s_reverb19_0x0000008103e387c0_Data },
    { "reverb20", 558410991552, &s_reverb20_0x0000008203e387c0_Data },
    { "reverb21", 562705958848, &s_reverb21_0x0000008303e387c0_Data },
    { "reverb22", 567000926144, &s_reverb22_0x0000008403e387c0_Data },
    { "reverb23", 571295893440, &s_reverb23_0x0000008503e387c0_Data },
    { "reverb24", 575590860736, &s_reverb24_0x0000008603e387c0_Data },
    { "cc_financial", 579885828032, &s_cc_financial_0x0000008703e387c0_Data },
    { "cc_suburbs", 584180795328, &s_cc_suburbs_0x0000008803e387c0_Data },
    { "cc_oldtown", 588475762624, &s_cc_oldtown_0x0000008903e387c0_Data },
    { "cc_park", 592770729920, &s_cc_park_0x0000008a03e387c0_Data },
    { "cc_urbanrez", 597065697216, &s_cc_urbanrez_0x0000008b03e387c0_Data },
    { "cc_danny", 601360664512, &s_cc_danny_0x0000008c03e387c0_Data },
    { "cc_xgames", 644310337472, &s_cc_xgames_0x0000009603e387c0_Data },
    { "cc_planb", 648605304768, &s_cc_planb_0x0000009703e387c0_Data },
    { "cc_outskirts", 657195239360, &s_cc_outskirts_0x0000009903e387c0_Data }
};

} // namespace Palette
} // namespace WorldPainter
