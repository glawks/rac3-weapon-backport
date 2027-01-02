# RAC3 weapons for Ratchet & Clank: Going Commando, on the Custom Weapon Framework.
#
#   python3 tools/fetch_sdk.py          # the SDK sdk.lock pins, into .sdk/
#   cmake -S . -B build -G Ninja && cmake --build build && ctest --test-dir build
#   python3 .sdk/openrac-mod-sdk-*/tools/package_mod.py build/package/rac3_weapons -o dist
#
# -DORW_FRAMEWORK_DIR=<a checkout of custom-weapon-framework> also tests against its registry.
cmake_minimum_required(VERSION 3.20)
project(rac3_weapons LANGUAGES C CXX)

if(MSVC)
  add_compile_options(/utf-8)
endif()

# The framework's header, framework.lock and the manifest must agree, now and at every build.
set(ROOT "${PROJECT_SOURCE_DIR}")
include(tools/check_framework_lock.cmake)
add_custom_target(framework_lock ALL
  COMMAND ${CMAKE_COMMAND} "-DROOT=${PROJECT_SOURCE_DIR}" -P "${PROJECT_SOURCE_DIR}/tools/check_framework_lock.cmake"
  VERBATIM)

if(NOT OpenRACMod_DIR)
  if(DEFINED OPENRAC_SDK)
    set(OpenRACMod_DIR "${OPENRAC_SDK}/cmake")
  else()
    file(READ "${CMAKE_CURRENT_SOURCE_DIR}/sdk.lock" lock)
    string(JSON sdk_version GET "${lock}" version)
    set(OpenRACMod_DIR "${CMAKE_CURRENT_SOURCE_DIR}/.sdk/openrac-mod-sdk-${sdk_version}/cmake")
    if(NOT EXISTS "${OpenRACMod_DIR}/OpenRACModConfig.cmake")
      message(FATAL_ERROR "No OpenRAC mod SDK ${sdk_version}: run python3 tools/fetch_sdk.py first")
    endif()
  endif()
endif()
find_package(OpenRACMod 1.42 REQUIRED)

function(rac3_target name)
  set_target_properties(${name} PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON POSITION_INDEPENDENT_CODE ON)
  add_dependencies(${name} framework_lock)
  if(NOT MSVC)
    target_compile_options(${name} PRIVATE -Wall -Wextra)
  endif()
endfunction()

# What every weapon may use. It never uses a weapon.
add_library(rac3_shared STATIC src/shared/missiles.cpp src/shared/damage.cpp src/shared/targeting.cpp src/shared/enemy_fades.cpp
  src/shared/rac3_data.cpp src/shared/gltf.cpp src/shared/picture.cpp src/shared/blast.cpp src/shared/lightning.cpp
  src/shared/shock.cpp)
target_include_directories(rac3_shared PUBLIC
  ${PROJECT_SOURCE_DIR}/src ${PROJECT_SOURCE_DIR}/third_party)
rac3_target(rac3_shared)

# One library for each weapon, which never uses another weapon (tests/check_boundaries.cmake).
add_library(rac3_ry3no STATIC src/weapons/ry3no/ry3no.cpp src/weapons/ry3no/rynocirator.cpp
  src/weapons/ry3no/effects.cpp src/weapons/ry3no/deaths.cpp src/weapons/ry3no/assets.cpp)
target_link_libraries(rac3_ry3no PUBLIC rac3_shared)
rac3_target(rac3_ry3no)

add_library(rac3_rift_inducer STATIC src/weapons/rift_inducer/rift_inducer.cpp
  src/weapons/rift_inducer/rifts.cpp src/weapons/rift_inducer/bolts.cpp
  src/weapons/rift_inducer/pictures.cpp src/weapons/rift_inducer/looks.cpp src/weapons/rift_inducer/assets.cpp)
target_link_libraries(rac3_rift_inducer PUBLIC rac3_shared)
rac3_target(rac3_rift_inducer)

add_library(rac3_disc_blade STATIC src/weapons/disc_blade/disc_blade.cpp src/weapons/disc_blade/discs.cpp
  src/weapons/disc_blade/pictures.cpp src/weapons/disc_blade/looks.cpp src/weapons/disc_blade/assets.cpp)
target_link_libraries(rac3_disc_blade PUBLIC rac3_shared)
rac3_target(rac3_disc_blade)

add_library(rac3_annihilator STATIC src/weapons/annihilator/annihilator.cpp src/weapons/annihilator/shots.cpp
  src/weapons/annihilator/effects.cpp src/weapons/annihilator/pictures.cpp src/weapons/annihilator/assets.cpp)
target_link_libraries(rac3_annihilator PUBLIC rac3_shared)
rac3_target(rac3_annihilator)
add_library(rac3_nitro_launcher STATIC src/weapons/nitro_launcher/nitro_launcher.cpp src/weapons/nitro_launcher/charges.cpp
  src/weapons/nitro_launcher/effects.cpp src/weapons/nitro_launcher/looks.cpp src/weapons/nitro_launcher/pictures.cpp
  src/weapons/nitro_launcher/assets.cpp)
target_link_libraries(rac3_nitro_launcher PUBLIC rac3_shared)
rac3_target(rac3_nitro_launcher)

add_library(rac3_spitting_hydra STATIC src/weapons/spitting_hydra/spitting_hydra.cpp src/weapons/spitting_hydra/storm.cpp
  src/weapons/spitting_hydra/looks.cpp src/weapons/spitting_hydra/pictures.cpp src/weapons/spitting_hydra/assets.cpp)
target_link_libraries(rac3_spitting_hydra PUBLIC rac3_shared)
rac3_target(rac3_spitting_hydra)

add_library(rac3_shock_blaster STATIC src/weapons/shock_blaster/shock_blaster.cpp src/weapons/shock_blaster/blaster.cpp
  src/weapons/shock_blaster/looks.cpp src/weapons/shock_blaster/pictures.cpp src/weapons/shock_blaster/assets.cpp)
target_link_libraries(rac3_shock_blaster PUBLIC rac3_shared)
rac3_target(rac3_shock_blaster)

add_library(rac3_n60_storm STATIC src/weapons/n60_storm/n60_storm.cpp src/weapons/n60_storm/storm.cpp
  src/weapons/n60_storm/looks.cpp src/weapons/n60_storm/pictures.cpp src/weapons/n60_storm/assets.cpp)
target_link_libraries(rac3_n60_storm PUBLIC rac3_shared)
rac3_target(rac3_n60_storm)

add_library(rac3_infector STATIC src/weapons/infector/infector.cpp src/weapons/infector/blobs.cpp
  src/weapons/infector/infection.cpp src/weapons/infector/looks.cpp src/weapons/infector/pictures.cpp
  src/weapons/infector/assets.cpp)
target_link_libraries(rac3_infector PUBLIC rac3_shared)
rac3_target(rac3_infector)

add_library(rac3_plasma_whip STATIC src/weapons/plasma_whip/plasma_whip.cpp src/weapons/plasma_whip/rope.cpp
  src/weapons/plasma_whip/waves.cpp src/weapons/plasma_whip/whip.cpp src/weapons/plasma_whip/looks.cpp
  src/weapons/plasma_whip/pictures.cpp src/weapons/plasma_whip/assets.cpp)
target_link_libraries(rac3_plasma_whip PUBLIC rac3_shared)
rac3_target(rac3_plasma_whip)

add_library(rac3_suck_cannon STATIC src/weapons/suck_cannon/suck_cannon.cpp src/weapons/suck_cannon/vortex.cpp
  src/weapons/suck_cannon/reel.cpp src/weapons/suck_cannon/shots.cpp src/weapons/suck_cannon/looks.cpp
  src/weapons/suck_cannon/pictures.cpp src/weapons/suck_cannon/assets.cpp)
target_link_libraries(rac3_suck_cannon PUBLIC rac3_shared)
rac3_target(rac3_suck_cannon)
add_library(rac3_agents_of_doom STATIC src/weapons/agents_of_doom/agents_of_doom.cpp src/weapons/agents_of_doom/agents.cpp
  src/weapons/agents_of_doom/walker.cpp src/weapons/agents_of_doom/shots.cpp src/weapons/agents_of_doom/parts.cpp
  src/weapons/agents_of_doom/looks.cpp src/weapons/agents_of_doom/pictures.cpp src/weapons/agents_of_doom/assets.cpp)
target_link_libraries(rac3_agents_of_doom PUBLIC rac3_shared)
rac3_target(rac3_agents_of_doom)

add_library(rac3_flux_rifle STATIC src/weapons/flux_rifle/flux_rifle.cpp src/weapons/flux_rifle/rifle.cpp
  src/weapons/flux_rifle/looks.cpp src/weapons/flux_rifle/pictures.cpp src/weapons/flux_rifle/assets.cpp)
target_link_libraries(rac3_flux_rifle PUBLIC rac3_shared)
rac3_target(rac3_flux_rifle)

add_library(rac3_holo_shield STATIC src/weapons/holo_shield/holo_shield.cpp src/weapons/holo_shield/shields.cpp
  src/weapons/holo_shield/looks.cpp src/weapons/holo_shield/pictures.cpp src/weapons/holo_shield/assets.cpp)
target_link_libraries(rac3_holo_shield PUBLIC rac3_shared)
rac3_target(rac3_holo_shield)

add_library(rac3_qwack_o_ray STATIC src/weapons/qwack_o_ray/qwack_o_ray.cpp src/weapons/qwack_o_ray/beam.cpp
  src/weapons/qwack_o_ray/ray.cpp src/weapons/qwack_o_ray/flock.cpp src/weapons/qwack_o_ray/parts.cpp
  src/weapons/qwack_o_ray/looks.cpp src/weapons/qwack_o_ray/pictures.cpp src/weapons/qwack_o_ray/assets.cpp)
target_link_libraries(rac3_qwack_o_ray PUBLIC rac3_shared)
rac3_target(rac3_qwack_o_ray)

openrac_add_mod(rac3_weapons MANIFEST openrac-mod.json SOURCES src/mod.cpp)
target_link_libraries(rac3_weapons PRIVATE rac3_ry3no rac3_rift_inducer rac3_disc_blade rac3_annihilator rac3_nitro_launcher
                      rac3_spitting_hydra rac3_shock_blaster rac3_n60_storm rac3_infector
                      rac3_plasma_whip rac3_suck_cannon rac3_agents_of_doom rac3_flux_rifle rac3_holo_shield
                      rac3_qwack_o_ray)
rac3_target(rac3_weapons)
if(MINGW)
  target_link_options(rac3_weapons PRIVATE -static)
endif()

add_custom_command(TARGET rac3_weapons POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_directory ${PROJECT_SOURCE_DIR}/assets
          ${CMAKE_BINARY_DIR}/package/rac3_weapons/assets)

include(CTest)
if(BUILD_TESTING)
  add_executable(ry3no_test tests/ry3no_test.cpp)
  target_link_libraries(ry3no_test PRIVATE rac3_ry3no)
  rac3_target(ry3no_test)
  add_test(NAME ry3no COMMAND ry3no_test)
  add_executable(rynocirator_test tests/rynocirator_test.cpp)
  target_link_libraries(rynocirator_test PRIVATE rac3_ry3no)
  rac3_target(rynocirator_test)
  add_test(NAME rynocirator COMMAND rynocirator_test)
  add_executable(rift_inducer_test tests/rift_inducer_test.cpp)
  target_link_libraries(rift_inducer_test PRIVATE rac3_rift_inducer)
  rac3_target(rift_inducer_test)
  add_test(NAME rift_inducer COMMAND rift_inducer_test)
  add_executable(rifts_test tests/rifts_test.cpp)
  target_link_libraries(rifts_test PRIVATE rac3_rift_inducer)
  rac3_target(rifts_test)
  add_test(NAME rifts COMMAND rifts_test)
  add_executable(bolts_test tests/bolts_test.cpp)
  target_link_libraries(bolts_test PRIVATE rac3_rift_inducer)
  rac3_target(bolts_test)
  add_test(NAME bolts COMMAND bolts_test)
  add_executable(looks_test tests/looks_test.cpp)
  target_link_libraries(looks_test PRIVATE rac3_rift_inducer)
  rac3_target(looks_test)
  add_test(NAME looks COMMAND looks_test)
  add_executable(disc_blade_test tests/disc_blade_test.cpp)
  target_link_libraries(disc_blade_test PRIVATE rac3_disc_blade)
  rac3_target(disc_blade_test)
  add_test(NAME disc_blade COMMAND disc_blade_test WORKING_DIRECTORY ${PROJECT_SOURCE_DIR})
  add_executable(discs_test tests/discs_test.cpp)
  target_link_libraries(discs_test PRIVATE rac3_disc_blade)
  rac3_target(discs_test)
  add_test(NAME discs COMMAND discs_test)
  add_executable(annihilator_test tests/annihilator_test.cpp)
  target_link_libraries(annihilator_test PRIVATE rac3_annihilator)
  rac3_target(annihilator_test)
  add_test(NAME annihilator COMMAND annihilator_test WORKING_DIRECTORY ${PROJECT_SOURCE_DIR})
  add_executable(shots_test tests/shots_test.cpp)
  target_link_libraries(shots_test PRIVATE rac3_annihilator)
  rac3_target(shots_test)
  add_test(NAME shots COMMAND shots_test)
  add_executable(nitro_launcher_test tests/nitro_launcher_test.cpp)
  target_link_libraries(nitro_launcher_test PRIVATE rac3_nitro_launcher)
  rac3_target(nitro_launcher_test)
  add_test(NAME nitro_launcher COMMAND nitro_launcher_test WORKING_DIRECTORY ${PROJECT_SOURCE_DIR})
  add_executable(charges_test tests/charges_test.cpp)
  target_link_libraries(charges_test PRIVATE rac3_nitro_launcher)
  rac3_target(charges_test)
  add_test(NAME charges COMMAND charges_test)
  add_executable(spitting_hydra_test tests/spitting_hydra_test.cpp)
  target_link_libraries(spitting_hydra_test PRIVATE rac3_spitting_hydra)
  rac3_target(spitting_hydra_test)
  add_test(NAME spitting_hydra COMMAND spitting_hydra_test WORKING_DIRECTORY ${PROJECT_SOURCE_DIR})
  add_executable(storm_test tests/storm_test.cpp)
  target_link_libraries(storm_test PRIVATE rac3_spitting_hydra)
  rac3_target(storm_test)
  add_test(NAME storm COMMAND storm_test)
  add_executable(shock_blaster_test tests/shock_blaster_test.cpp)
  target_link_libraries(shock_blaster_test PRIVATE rac3_shock_blaster)
  rac3_target(shock_blaster_test)
  add_test(NAME shock_blaster COMMAND shock_blaster_test WORKING_DIRECTORY ${PROJECT_SOURCE_DIR})
  add_executable(blaster_test tests/blaster_test.cpp)
  target_link_libraries(blaster_test PRIVATE rac3_shock_blaster)
  rac3_target(blaster_test)
  add_test(NAME blaster COMMAND blaster_test)
  add_executable(n60_storm_test tests/n60_storm_test.cpp)
  target_link_libraries(n60_storm_test PRIVATE rac3_n60_storm)
  rac3_target(n60_storm_test)
  add_test(NAME n60_storm COMMAND n60_storm_test WORKING_DIRECTORY ${PROJECT_SOURCE_DIR})
  add_executable(bullets_test tests/bullets_test.cpp)
  target_link_libraries(bullets_test PRIVATE rac3_n60_storm)
  rac3_target(bullets_test)
  add_test(NAME bullets COMMAND bullets_test)
  add_executable(infector_test tests/infector_test.cpp)
  target_link_libraries(infector_test PRIVATE rac3_infector)
  rac3_target(infector_test)
  add_test(NAME infector COMMAND infector_test WORKING_DIRECTORY ${PROJECT_SOURCE_DIR})
  add_executable(blobs_test tests/blobs_test.cpp)
  target_link_libraries(blobs_test PRIVATE rac3_infector)
  rac3_target(blobs_test)
  add_test(NAME blobs COMMAND blobs_test)
  add_executable(plasma_whip_test tests/plasma_whip_test.cpp)
  target_link_libraries(plasma_whip_test PRIVATE rac3_plasma_whip)
  rac3_target(plasma_whip_test)
  add_test(NAME plasma_whip COMMAND plasma_whip_test WORKING_DIRECTORY ${PROJECT_SOURCE_DIR})
  add_executable(whip_test tests/whip_test.cpp)
  target_link_libraries(whip_test PRIVATE rac3_plasma_whip)
  rac3_target(whip_test)
  add_test(NAME whip COMMAND whip_test)
  add_executable(suck_cannon_test tests/suck_cannon_test.cpp)
  target_link_libraries(suck_cannon_test PRIVATE rac3_suck_cannon)
  rac3_target(suck_cannon_test)
  add_test(NAME suck_cannon COMMAND suck_cannon_test WORKING_DIRECTORY ${PROJECT_SOURCE_DIR})
  add_executable(vortex_test tests/vortex_test.cpp)
  target_link_libraries(vortex_test PRIVATE rac3_suck_cannon)
  rac3_target(vortex_test)
  add_test(NAME vortex COMMAND vortex_test)
  add_executable(agents_of_doom_test tests/agents_of_doom_test.cpp)
  target_link_libraries(agents_of_doom_test PRIVATE rac3_agents_of_doom)
  rac3_target(agents_of_doom_test)
  add_test(NAME agents_of_doom COMMAND agents_of_doom_test WORKING_DIRECTORY ${PROJECT_SOURCE_DIR})
  add_executable(agents_test tests/agents_test.cpp)
  target_link_libraries(agents_test PRIVATE rac3_agents_of_doom)
  rac3_target(agents_test)
  add_test(NAME agents COMMAND agents_test)
  add_executable(flux_rifle_test tests/flux_rifle_test.cpp)
  target_link_libraries(flux_rifle_test PRIVATE rac3_flux_rifle)
  rac3_target(flux_rifle_test)
  add_test(NAME flux_rifle COMMAND flux_rifle_test WORKING_DIRECTORY ${PROJECT_SOURCE_DIR})
  add_executable(holo_shield_test tests/holo_shield_test.cpp)
  target_link_libraries(holo_shield_test PRIVATE rac3_holo_shield)
  rac3_target(holo_shield_test)
  add_test(NAME holo_shield COMMAND holo_shield_test WORKING_DIRECTORY ${PROJECT_SOURCE_DIR})
  add_executable(shields_test tests/shields_test.cpp)
  target_link_libraries(shields_test PRIVATE rac3_holo_shield)
  rac3_target(shields_test)
  add_test(NAME shields COMMAND shields_test)
  add_executable(qwack_o_ray_test tests/qwack_o_ray_test.cpp)
  target_link_libraries(qwack_o_ray_test PRIVATE rac3_qwack_o_ray)
  rac3_target(qwack_o_ray_test)
  add_test(NAME qwack_o_ray COMMAND qwack_o_ray_test WORKING_DIRECTORY ${PROJECT_SOURCE_DIR})
  add_executable(flock_test tests/flock_test.cpp)
  target_link_libraries(flock_test PRIVATE rac3_qwack_o_ray)
  rac3_target(flock_test)
  add_test(NAME flock COMMAND flock_test)
  add_executable(rifle_test tests/rifle_test.cpp)
  target_link_libraries(rifle_test PRIVATE rac3_flux_rifle)
  rac3_target(rifle_test)
  add_test(NAME rifle COMMAND rifle_test)
  add_executable(missiles_test tests/missiles_test.cpp)
  target_link_libraries(missiles_test PRIVATE rac3_shared)
  rac3_target(missiles_test)
  add_test(NAME missiles COMMAND missiles_test)
  add_executable(damage_test tests/damage_test.cpp)
  target_link_libraries(damage_test PRIVATE rac3_shared)
  rac3_target(damage_test)
  add_test(NAME damage COMMAND damage_test)
  add_executable(targeting_test tests/targeting_test.cpp)
  target_link_libraries(targeting_test PRIVATE rac3_shared)
  rac3_target(targeting_test)
  add_test(NAME targeting COMMAND targeting_test)
  add_executable(blast_test tests/blast_test.cpp)
  target_link_libraries(blast_test PRIVATE rac3_shared)
  rac3_target(blast_test)
  add_test(NAME blast COMMAND blast_test)
  add_executable(effects_test tests/effects_test.cpp)
  target_link_libraries(effects_test PRIVATE rac3_ry3no)
  rac3_target(effects_test)
  add_test(NAME effects COMMAND effects_test)
  add_executable(deaths_test tests/deaths_test.cpp)
  target_link_libraries(deaths_test PRIVATE rac3_ry3no)
  rac3_target(deaths_test)
  add_test(NAME deaths COMMAND deaths_test)
  add_executable(rac3_data_test tests/rac3_data_test.cpp)
  target_link_libraries(rac3_data_test PRIVATE rac3_ry3no rac3_rift_inducer rac3_annihilator rac3_nitro_launcher
                        rac3_spitting_hydra rac3_shock_blaster rac3_n60_storm rac3_infector
                        rac3_plasma_whip rac3_suck_cannon rac3_agents_of_doom rac3_flux_rifle rac3_holo_shield
                      rac3_qwack_o_ray)
  rac3_target(rac3_data_test)
  add_test(NAME rac3_data COMMAND rac3_data_test)
  add_executable(gun_test tests/gun_test.cpp)
  target_link_libraries(gun_test PRIVATE rac3_ry3no)
  rac3_target(gun_test)
  add_test(NAME gun COMMAND gun_test)
  add_test(NAME boundaries COMMAND ${CMAKE_COMMAND} "-DROOT=${PROJECT_SOURCE_DIR}" -P
           "${PROJECT_SOURCE_DIR}/tests/check_boundaries.cmake")
  if(ORW_FRAMEWORK_DIR)
    add_executable(framework_registry_test tests/framework_registry_test.cpp
                   ${ORW_FRAMEWORK_DIR}/src/core/registry.cpp ${ORW_FRAMEWORK_DIR}/src/backend/rac2/proxy_backend.cpp)
    target_include_directories(framework_registry_test PRIVATE ${ORW_FRAMEWORK_DIR}/src)
    target_link_libraries(framework_registry_test PRIVATE rac3_ry3no rac3_rift_inducer rac3_disc_blade rac3_annihilator
                          rac3_nitro_launcher rac3_spitting_hydra rac3_shock_blaster rac3_n60_storm rac3_infector
                          rac3_plasma_whip rac3_suck_cannon rac3_agents_of_doom rac3_flux_rifle rac3_holo_shield
                      rac3_qwack_o_ray)
    rac3_target(framework_registry_test)
    add_test(NAME framework_registry COMMAND framework_registry_test)
  endif()
endif()
