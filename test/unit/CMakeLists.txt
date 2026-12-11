# SWE.4 unit tests: SOURCES = module under test only (instrumented for MC/DC).
# Same-component collaborators already unit tested are linked uninstrumented in FAKES;
# other components and the rule table (for door-decision combinations) are Google Mock fakes.
add_sw_test(NAME FieldCheck SOURCES src/input_validator/field_check.c
            TESTS test/unit/test_field_check.cpp INCLUDES test/support)
add_sw_test(NAME Freshness SOURCES src/input_validator/freshness.c
            TESTS test/unit/test_freshness.cpp)
add_sw_test(NAME InputValidator SOURCES src/input_validator/input_validator.c
            TESTS test/unit/test_input_validator.cpp
            FAKES src/input_validator/field_check.c src/input_validator/freshness.c
            INCLUDES test/support)
add_sw_test(NAME ArbiterRules SOURCES src/arbiter/arbiter_rules.c
            TESTS test/unit/test_arbiter_rules.cpp)
add_sw_test(NAME Arbiter SOURCES src/arbiter/arbiter.c
            TESTS test/unit/test_arbiter.cpp FAKES test/fakes/fake_arbiter_rules.cpp)
add_sw_test(NAME ChildLock SOURCES src/childlock/childlock.c
            TESTS test/unit/test_childlock.cpp
            FAKES test/fakes/fake_input_validator.cpp test/fakes/fake_arbiter.cpp
            INCLUDES test/support)
