# SWE.5 integration tests, bottom-up (ITS 2): every stage uses real components only.
set(IV_SRC src/input_validator/field_check.c src/input_validator/freshness.c src/input_validator/input_validator.c)
set(AR_SRC src/arbiter/arbiter_rules.c src/arbiter/arbiter.c)
add_sw_test(NAME Stage1InputValidator SOURCES ${IV_SRC}
            TESTS test/integration/test_it_stage1_input_validator.cpp INCLUDES test/support)
add_sw_test(NAME Stage2Arbiter SOURCES ${IV_SRC} ${AR_SRC}
            TESTS test/integration/test_it_stage2_arbiter.cpp INCLUDES test/support)
add_sw_test(NAME Stage3ChildLock SOURCES ${IV_SRC} ${AR_SRC} src/childlock/childlock.c
            TESTS test/integration/test_it_stage3_childlock.cpp INCLUDES test/support)
