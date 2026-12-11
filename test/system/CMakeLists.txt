# SWE.6 system tests: the whole SW through IF-ChildLock (black box).
add_sw_test(NAME Sprint01
            SOURCES src/input_validator/field_check.c src/input_validator/freshness.c
                    src/input_validator/input_validator.c src/arbiter/arbiter_rules.c
                    src/arbiter/arbiter.c src/childlock/childlock.c
            TESTS test/system/test_system_sprint01.cpp INCLUDES test/support)
