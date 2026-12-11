# TDD tests (CLAUDE.md 1.5): measured separately in build/tdd/.
set(IV_SRC src/input_validator/field_check.c src/input_validator/freshness.c src/input_validator/input_validator.c)
set(AR_SRC src/arbiter/arbiter_rules.c src/arbiter/arbiter.c)

add_sw_test(NAME FieldCheck SOURCES src/input_validator/field_check.c
            TESTS test/tdd/test_tdd_field_check.cpp INCLUDES test/support)
add_sw_test(NAME Freshness SOURCES src/input_validator/freshness.c
            TESTS test/tdd/test_tdd_freshness.cpp)
add_sw_test(NAME InputValidator SOURCES ${IV_SRC}
            TESTS test/tdd/test_tdd_input_validator.cpp INCLUDES test/support)
add_sw_test(NAME Arbiter SOURCES ${AR_SRC}
            TESTS test/tdd/test_tdd_arbiter.cpp)
add_sw_test(NAME ChildLock SOURCES ${IV_SRC} ${AR_SRC} src/childlock/childlock.c
            TESTS test/tdd/test_tdd_childlock.cpp INCLUDES test/support)
