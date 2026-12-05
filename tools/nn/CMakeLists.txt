# nn as it came over on 2026-12-05: the pipeline's own sources, copied as they
# are, and the tools its Makefile builds, built the way the Makefile builds them.
#
# The Makefile is the description this file follows: one executable per rule,
# `-std=c99 -Wall -Wextra`, `-I src` where the rule passes it, and `m` or `z`
# where the rule links them. The optimisation level is left to the build type,
# so a Debug tree stays debuggable; nothing else about the tools is changed.
#
# Two kinds of target leave that description, on purpose: the tools whose rules
# in the Makefile cannot compile the file as written (`build_eicu_hazard`, see
# below), and the tools that read XPORT or CSV — since 2026-12-05 they read
# through lh/core/xpt and lh/core/csv and link the library.
#
# What is not built here, and why:
#
#   * the eight tools that link `libeva.a` (`check_eva_day`, `check_eva_norms`,
#     `check_eva_people`, `check_eva_child_norm`, `check_eva_sepsis`,
#     `check_eva_organ_mass`, `check_eva_outcome`, `check_eva_dynamics`) — lh is
#     what eva is built on, so a target of lh cannot link eva back;
#   * `emit_eva_norms` and `norms_check`, whose rules compile
#     `$(OUT)/norms_weights.c`, a file the pipeline itself writes;
#   * the tools that have no rule in the Makefile at all (the probes, the
#     one-off readers, the fetch scripts): they are copied, and nothing builds
#     them.
#
# The targets are named `lh_nn_<tool>`, after the Makefile's target names, under
# the `lh_` prefix every target of this project carries (`lh`, `lh_test_*`,
# `lh_bench_*`).

if (MSVC)
    message(FATAL_ERROR "tools/nn is built the way its Makefile builds it (gcc or clang); MSVC has no -std=c99")
endif ()

# The tools that read XPORT ask the brick for a number (lh_xpt_try_get_number),
# which exists only with a real type: a library built with
# LH_LIBRARY_OPTION_REAL=NONE has no lh_real_t at all. FLOAT builds, but the
# numbers then come out as float where nn read them as double.
if (LH_LIBRARY_OPTION_REAL STREQUAL "NONE")
    message(FATAL_ERROR "tools/nn reads XPORT through lh/core/xpt and needs "
            "LH_LIBRARY_OPTION_REAL to be DOUBLE or FLOAT (got NONE)")
endif ()

set(NN_SRC_DIR ${CMAKE_CURRENT_SOURCE_DIR}/src)
set(NN_TOOLS_DIR ${CMAKE_CURRENT_SOURCE_DIR}/tools)

find_package(ZLIB QUIET)

# nn_add_tool(<name> [M] [Z] [SRC] [LH] <sources...>)
#
# M   — link libm, as a rule with `-lm` does
# Z   — link zlib, as a rule with `-lz` does; skipped with a warning when zlib
#       is not found
# SRC — add src/ to the include path, as a rule with `-I $(SRC)` does
# LH  — link the library: the tool reads through a brick of lh
function(nn_add_tool name)
    set(options M Z SRC LH)
    cmake_parse_arguments(NN "${options}" "" "" ${ARGN})

    if (NN_Z AND NOT ZLIB_FOUND)
        message(WARNING "lh_nn_${name} links zlib and it was not found: the tool is not built")
        return()
    endif ()

    add_executable(lh_nn_${name} ${NN_UNPARSED_ARGUMENTS})
    target_compile_options(lh_nn_${name} PRIVATE -std=c99 -Wall -Wextra)

    if (NN_SRC)
        target_include_directories(lh_nn_${name} PRIVATE ${NN_SRC_DIR})
    endif ()
    if (NN_M)
        target_link_libraries(lh_nn_${name} PRIVATE m)
    endif ()
    if (NN_Z)
        target_link_libraries(lh_nn_${name} PRIVATE ZLIB::ZLIB)
    endif ()
    if (NN_LH)
        target_link_libraries(lh_nn_${name} PRIVATE lh)
    endif ()
endfunction()

# --- src/: the four binaries of the pipeline itself -----------------------------

nn_add_tool(prepare LH ${NN_SRC_DIR}/prepare.c)
nn_add_tool(dump LH ${NN_SRC_DIR}/dump.c)
nn_add_tool(train_norms SRC ${NN_SRC_DIR}/nn.c ${NN_SRC_DIR}/train_norms.c)

# --- tools/: one target per rule of the Makefile that needs nothing from eva -----

nn_add_tool(build_day_states ${NN_TOOLS_DIR}/build_day_states.c)
nn_add_tool(build_sepsis_states ${NN_TOOLS_DIR}/build_sepsis_states.c)
nn_add_tool(scan_ranges ${NN_TOOLS_DIR}/scan_ranges.c)
nn_add_tool(day_drift_stats ${NN_TOOLS_DIR}/day_drift_stats.c)
nn_add_tool(train_day_model M SRC ${NN_SRC_DIR}/nn.c ${NN_TOOLS_DIR}/train_day_model.c)

nn_add_tool(emit_people ${NN_TOOLS_DIR}/emit_people.c)
nn_add_tool(emit_eva_published_norms ${NN_TOOLS_DIR}/emit_eva_published_norms.c)
nn_add_tool(calc_published_false_alarm M ${NN_TOOLS_DIR}/calc_published_false_alarm.c)
nn_add_tool(emit_hapin_children ${NN_TOOLS_DIR}/emit_hapin_children.c)
nn_add_tool(emit_hapin_child_bounds M ${NN_TOOLS_DIR}/emit_hapin_child_bounds.c)
nn_add_tool(check_hapin_pediatric M ${NN_TOOLS_DIR}/check_hapin_pediatric.c)
nn_add_tool(emit_eva_awake_child ${NN_TOOLS_DIR}/emit_eva_awake_child.c)
nn_add_tool(emit_eva_infection_curve M ${NN_TOOLS_DIR}/emit_eva_infection_curve.c)
nn_add_tool(emit_eva_infection_dysfunction M ${NN_TOOLS_DIR}/emit_eva_infection_dysfunction.c)

nn_add_tool(build_mimic_states Z ${NN_TOOLS_DIR}/build_mimic_states.c)
nn_add_tool(check_eva_treatment M SRC ${NN_TOOLS_DIR}/check_eva_treatment.c)
nn_add_tool(sofa6_coverage SRC ${NN_TOOLS_DIR}/sofa6_coverage.c)
nn_add_tool(emit_eva_day_norms ${NN_TOOLS_DIR}/emit_eva_day_norms.c)
nn_add_tool(emit_eva_organ_mass ${NN_TOOLS_DIR}/emit_eva_organ_mass.c)
nn_add_tool(build_cinc2012_states SRC ${NN_TOOLS_DIR}/build_cinc2012_states.c)
nn_add_tool(check_cinc2012_sofa M SRC ${NN_TOOLS_DIR}/check_cinc2012_sofa.c)
nn_add_tool(build_eicu_states Z SRC ${NN_TOOLS_DIR}/build_eicu_states.c)
nn_add_tool(check_eicu_sofa M SRC ${NN_TOOLS_DIR}/check_eicu_sofa.c)
nn_add_tool(emit_eva_treatment ${NN_TOOLS_DIR}/emit_eva_treatment.c)
nn_add_tool(check_outcome_risk M SRC ${NN_TOOLS_DIR}/check_outcome_risk.c)
# The Makefile's rule for this one passes no `-I $(SRC)`, and the file includes
# "sofa.h", which lives in src/: the rule as written does not compile it, so the
# include path is added here.
nn_add_tool(build_eicu_hazard Z SRC ${NN_TOOLS_DIR}/build_eicu_hazard.c)
nn_add_tool(emit_eva_outcome M SRC ${NN_TOOLS_DIR}/emit_eva_outcome.c)
nn_add_tool(probe_eicu_dynamics Z ${NN_TOOLS_DIR}/probe_eicu_dynamics.c)
nn_add_tool(emit_eva_dynamics Z SRC ${NN_TOOLS_DIR}/emit_eva_dynamics.c)

nn_add_tool(check_sleep_edf ${NN_TOOLS_DIR}/check_sleep_edf.c)

# The readers of the formats lh has bricks for. Since 2026-12-05 they read
# through lh/core/xpt, lh/core/csv and lh/core/web/json: nn's own XPORT reader,
# its CSV reader and its JSON parser are gone, and these targets link the
# library. The tools still write CSV themselves — lh has no CSV writer.
nn_add_tool(measure_nhanes_disease LH ${NN_TOOLS_DIR}/measure_nhanes_disease.c)
nn_add_tool(emit_eva_body_disease M LH ${NN_TOOLS_DIR}/emit_eva_body_disease.c)
nn_add_tool(read_wb_json LH ${NN_TOOLS_DIR}/read_wb_json.c)
nn_add_tool(build_world_panel LH ${NN_TOOLS_DIR}/build_world_panel.c)
nn_add_tool(emit_eva_world_country M LH ${NN_TOOLS_DIR}/emit_eva_world_country.c)
