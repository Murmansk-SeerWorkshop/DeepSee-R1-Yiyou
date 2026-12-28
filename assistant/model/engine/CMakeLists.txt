cmake_minimum_required(VERSION 3.18)
project(SimulationBattleSystem LANGUAGES CXX)

if(POLICY CMP0167)
    cmake_policy(SET CMP0167 NEW)
endif()

set(CMAKE_CXX_STANDARD 20)





if(SBS_FUZZ_SANITIZERS)
    add_compile_options(-fsanitize=address,undefined -fno-sanitize-recover=undefined
                        -fno-omit-frame-pointer -g -DSBS_FUZZ_AUDIT=1)
    add_link_options(-fsanitize=address,undefined)
endif()


set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

option(BUILD_SMOKE_TEST "Build smoke test executable" ON)
option(BUILD_TRAINING_CLI "Build training command-line client" ON)
option(BATTLE_FSM_VERBOSE_DEFAULT "Enable verbose FSM trace by default" OFF)

find_package(SQLite3 REQUIRED)
find_package(Threads REQUIRED)



find_path(NLOHMANN_INCLUDE_DIR nlohmann/json.hpp
    PATHS ${CMAKE_CURRENT_SOURCE_DIR}/third_party NO_DEFAULT_PATH)
if(NOT NLOHMANN_INCLUDE_DIR)
    find_path(NLOHMANN_INCLUDE_DIR nlohmann/json.hpp)
endif()



add_library(sbs_rand SHARED src/utils/sbs_rand.cpp)
set_target_properties(sbs_rand PROPERTIES WINDOWS_EXPORT_ALL_SYMBOLS ON)
target_include_directories(sbs_rand PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)

set(SIM_CORE_SOURCES
    src/primitives/battle_primitives.cpp
    src/db/official_data_repository.cpp
    src/effects/effect.cpp
    src/effects/effect_meta.cpp
    src/effects/effect_unit.cpp
    src/effects/effect_unit_parser.cpp
    src/effects/effect_unit_loader.cpp
    src/effects/core_api.cpp
    src/effects/display_registry.cpp
    src/effects/timed_bucket.cpp
    src/effects/damage_pipeline.cpp
    src/effects/pink_damage_pipeline.cpp
    src/effects/common_trait.cpp
    src/entities/pet_factory.cpp
    src/entities/numerical-properties.cpp
    src/entities/elemental-attributes.cpp
    src/entities/skills.cpp
    src/entities/seer-robot.cpp
    src/entities/soul_mark_manager.cpp
    src/entities/suit_manager.cpp
    src/entities/suit.cpp
    src/fsm/battleContext.cpp
    src/fsm/battleFsm.cpp
    src/fsm/battle_clone.cpp
    src/fsm/chance_dispatch.cpp
    src/fsm/local_battle_control.cpp
    src/fsm/battle_mutate.cpp
    src/fsm/state_snapshot.cpp
    src/utils/dynamic_library.cpp
)

add_library(sim_core STATIC ${SIM_CORE_SOURCES})
target_include_directories(sim_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_include_directories(sim_core PRIVATE ${NLOHMANN_INCLUDE_DIR})
target_link_libraries(sim_core
    PUBLIC
        SQLite::SQLite3
        Threads::Threads
        ${CMAKE_DL_LIBS}
        sbs_rand
)

if(BATTLE_FSM_VERBOSE_DEFAULT)
    target_compile_definitions(sim_core PUBLIC BATTLE_FSM_VERBOSE_DEFAULT=1)
endif()





set(SIM_NET_SOURCES
    src/net/poller_platform.cpp
    src/net/reactor.cpp
)
add_library(sim_net STATIC ${SIM_NET_SOURCES})
target_include_directories(sim_net PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(sim_net PUBLIC Threads::Threads)
if(WIN32)

    target_link_libraries(sim_net PUBLIC ws2_32)
endif()



set(SIM_SERVER_SOURCES
    src/server/service.cpp
    src/server/room.cpp
    src/server/session.cpp
    src/server/battle_init.cpp
    src/server/legal_actions.cpp
    src/server/output_json.cpp
)
add_executable(sim_server src/server/main.cpp ${SIM_SERVER_SOURCES})
target_include_directories(sim_server PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${NLOHMANN_INCLUDE_DIR}
)
target_link_libraries(sim_server PRIVATE sim_core sim_net)

add_executable(sim_selfplay src/selfplay/main.cpp src/server/battle_init.cpp src/server/legal_actions.cpp)
target_include_directories(sim_selfplay PRIVATE ${NLOHMANN_INCLUDE_DIR})
target_link_libraries(sim_selfplay PRIVATE sim_core)




if(NOT WIN32 AND EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/test/test_net_reactor.cpp)
    add_executable(sim_net_test test/test_net_reactor.cpp)
    target_include_directories(sim_net_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
    target_link_libraries(sim_net_test PRIVATE sim_net)
endif()




if(NOT WIN32 AND EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/test/test_server_e2e.cpp)
    add_executable(sim_server_e2e_test test/test_server_e2e.cpp ${SIM_SERVER_SOURCES})
    target_include_directories(sim_server_e2e_test PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
        ${NLOHMANN_INCLUDE_DIR}
    )
    target_link_libraries(sim_server_e2e_test PRIVATE sim_core sim_net)
endif()


if(BUILD_SMOKE_TEST AND EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/test/test.cpp)
    add_executable(sim_smoke_test test/test.cpp)
    target_include_directories(sim_smoke_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
    target_link_libraries(sim_smoke_test PRIVATE sim_core)


    file(GLOB SCENARIO_SOURCES CONFIGURE_DEPENDS
        ${CMAKE_CURRENT_SOURCE_DIR}/test/scenario/scenario_*.cpp)
    list(SORT SCENARIO_SOURCES)
    foreach(scenario_src IN LISTS SCENARIO_SOURCES)
        get_filename_component(scenario_name "${scenario_src}" NAME_WE)  # scenario_023_selfdestruct_legacy
        add_executable(sim_${scenario_name} "${scenario_src}")
        target_include_directories(sim_${scenario_name} PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/include
            ${NLOHMANN_INCLUDE_DIR}   # 场景按需 include src/server/*.cpp（JSON 解码复用）时需要
        )
        target_link_libraries(sim_${scenario_name} PRIVATE sim_core)
    endforeach()
endif()





if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/examples/public/demo_scenario.cpp)
    file(GLOB PUBLIC_EXAMPLE_SOURCES CONFIGURE_DEPENDS
        ${CMAKE_CURRENT_SOURCE_DIR}/examples/public/*.cpp)
    list(SORT PUBLIC_EXAMPLE_SOURCES)
    foreach(example_src IN LISTS PUBLIC_EXAMPLE_SOURCES)
        get_filename_component(example_name "${example_src}" NAME_WE)
        add_executable(sim_${example_name} "${example_src}")
        target_include_directories(sim_${example_name} PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/include
            ${CMAKE_CURRENT_SOURCE_DIR}/examples/public
            ${NLOHMANN_INCLUDE_DIR}
        )
        target_link_libraries(sim_${example_name} PRIVATE sim_core)
    endforeach()

    if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR AND TARGET sim_native_branch_regression)
        enable_testing()
        set(PUBLIC_TEST_RUNTIME "${CMAKE_CURRENT_BINARY_DIR}/public-test-runtime")
        file(MAKE_DIRECTORY "${PUBLIC_TEST_RUNTIME}")
        foreach(example IN ITEMS demo_scenario native_branch_demo native_branch_regression)
            add_test(NAME public_${example} COMMAND sim_${example})
            set_tests_properties(public_${example} PROPERTIES WORKING_DIRECTORY "${PUBLIC_TEST_RUNTIME}" TIMEOUT 30)
        endforeach()
    endif()
    message(STATUS "公开示例包：${PUBLIC_EXAMPLE_SOURCES}")
endif()

if(BUILD_TRAINING_CLI)

    add_executable(sim_training_cli tools/training_cli.cpp)
    target_include_directories(sim_training_cli PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
        ${NLOHMANN_INCLUDE_DIR}
    )
    target_link_libraries(sim_training_cli PRIVATE sim_net Threads::Threads)
endif()




option(SBS_FUZZ_SANITIZERS "Fuzz 构建变体：本目录所有目标加 ASan+UBSan" OFF)







option(SBS_ID_COLLISION_CHECK "效果 id 撞号审计（注册来源采集 + 宿主侧比对）" ON)
option(SBS_ID_COLLISION_STRICT "撞号即失败（严格模式，门禁用）" OFF)

if(SBS_ID_COLLISION_CHECK)
    add_compile_definitions(SBS_ID_COLLISION_CHECK)
endif()
if(SBS_ID_COLLISION_STRICT)
    add_compile_definitions(SBS_ID_COLLISION_STRICT)
endif()

if(BUILD_SMOKE_TEST AND EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/test/test_id_collision.cpp)
    foreach(check_flag RANGE 0 1)
        foreach(strict_flag RANGE 0 1)
            set(audit_test sim_id_collision_check${check_flag}_strict${strict_flag})
            add_executable(${audit_test} test/test_id_collision.cpp)
            target_include_directories(${audit_test} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
            target_compile_definitions(${audit_test} PRIVATE
                SBS_ID_COLLISION_TEST_CHECK=${check_flag}
                SBS_ID_COLLISION_TEST_STRICT=${strict_flag})
        endforeach()
    endforeach()
endif()
if(BUILD_SMOKE_TEST AND EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/test/test_id_collision_registration.cpp)
    add_executable(sim_id_collision_registration test/test_id_collision_registration.cpp)
    target_link_libraries(sim_id_collision_registration PRIVATE sim_core)
endif()


if(NOT WIN32 AND EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/test/fuzz/fuzz_battle.cpp)
    add_executable(sim_fuzz_battle
        test/fuzz/fuzz_battle.cpp
        src/server/legal_actions.cpp   # compute_legal_actions —— fuzz 驱动的合法动作源
    )
    target_include_directories(sim_fuzz_battle PRIVATE
        ${NLOHMANN_INCLUDE_DIR}
        ${CMAKE_CURRENT_SOURCE_DIR}/include
    )
    target_link_libraries(sim_fuzz_battle PRIVATE sim_core sbs_rand)  # 生成、驱动和对局各用独立的 MINSTD 状态
endif()








if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/resources/moves_lib/stat_dispel.cpp
   AND EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/resources/soul_lib/legacy_guards.cpp
   AND EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/resources/suit_lib/lib_1.cpp)




file(GLOB MOVES_PLUGIN_SOURCES CONFIGURE_DEPENDS
    ${CMAKE_CURRENT_SOURCE_DIR}/resources/moves_lib/*.cpp)
list(SORT MOVES_PLUGIN_SOURCES)
add_library(moves_plugin SHARED ${MOVES_PLUGIN_SOURCES})
target_include_directories(moves_plugin PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
set_target_properties(moves_plugin PROPERTIES
    OUTPUT_NAME "lib_1"
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/plugins/moves_lib"


    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/plugins/moves_lib"
    ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/plugins/moves_lib"
)




file(GLOB SOUL_PLUGIN_SOURCES CONFIGURE_DEPENDS
    ${CMAKE_CURRENT_SOURCE_DIR}/resources/soul_lib/*.cpp)
list(SORT SOUL_PLUGIN_SOURCES)
add_library(soul_plugin SHARED ${SOUL_PLUGIN_SOURCES})
target_include_directories(soul_plugin PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
set_target_properties(soul_plugin PROPERTIES
    OUTPUT_NAME "lib_1"
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/plugins/soul_lib"
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/plugins/soul_lib"
    ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/plugins/soul_lib"
)










add_custom_target(moves_plugin_deploy ALL
    COMMAND ${CMAKE_COMMAND} -E make_directory "${CMAKE_CURRENT_SOURCE_DIR}/resources/moves_lib"
    COMMAND ${CMAKE_COMMAND} -E copy "$<TARGET_FILE:moves_plugin>" "${CMAKE_CURRENT_SOURCE_DIR}/resources/moves_lib/"
    DEPENDS moves_plugin
    COMMENT "部署 moves_plugin → resources/moves_lib/liblib_1.dylib"
)

add_custom_target(soul_plugin_deploy ALL
    COMMAND ${CMAKE_COMMAND} -E make_directory "${CMAKE_CURRENT_SOURCE_DIR}/resources/soul_lib"
    COMMAND ${CMAKE_COMMAND} -E copy "$<TARGET_FILE:soul_plugin>" "${CMAKE_CURRENT_SOURCE_DIR}/resources/soul_lib/"
    DEPENDS soul_plugin
    COMMENT "部署 soul_plugin → resources/soul_lib/liblib_1.dylib"
)




file(GLOB SUIT_PLUGIN_SOURCES CONFIGURE_DEPENDS
    ${CMAKE_CURRENT_SOURCE_DIR}/resources/suit_lib/*.cpp)
list(SORT SUIT_PLUGIN_SOURCES)
add_library(suit_plugin SHARED ${SUIT_PLUGIN_SOURCES})
target_include_directories(suit_plugin PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
set_target_properties(suit_plugin PROPERTIES
    OUTPUT_NAME "lib_1"
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/plugins/suit_lib"
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/plugins/suit_lib"
    ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/plugins/suit_lib"
)

add_custom_target(suit_plugin_deploy ALL
    COMMAND ${CMAKE_COMMAND} -E make_directory "${CMAKE_CURRENT_SOURCE_DIR}/resources/suit_lib"
    COMMAND ${CMAKE_COMMAND} -E copy "$<TARGET_FILE:suit_plugin>" "${CMAKE_CURRENT_SOURCE_DIR}/resources/suit_lib/"
    DEPENDS suit_plugin
    COMMENT "部署 suit_plugin → resources/suit_lib/liblib_1.dylib"
)

target_link_libraries(moves_plugin PRIVATE sbs_rand)
target_link_libraries(soul_plugin PRIVATE sbs_rand)
target_link_libraries(suit_plugin PRIVATE sbs_rand)
endif()
