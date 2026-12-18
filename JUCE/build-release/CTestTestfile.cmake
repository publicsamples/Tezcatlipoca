# CMake generated Testfile for 
# Source directory: /Users/rick/Documents/GitHub/Tezcatlipoca/JUCE
# Build directory: /Users/rick/Documents/GitHub/Tezcatlipoca/JUCE/build-release
# 
# This file includes the relevant testing commands required for 
# testing this directory and lists subdirectories to be tested as well.
add_test([=[crossfade_curves]=] "/Users/rick/Documents/GitHub/Tezcatlipoca/JUCE/build-release/tez_crossfade_test")
set_tests_properties([=[crossfade_curves]=] PROPERTIES  _BACKTRACE_TRIPLES "/Users/rick/Documents/GitHub/Tezcatlipoca/JUCE/CMakeLists.txt;19;add_test;/Users/rick/Documents/GitHub/Tezcatlipoca/JUCE/CMakeLists.txt;0;")
add_test([=[granular_voice_behaviour]=] "/Users/rick/Documents/GitHub/Tezcatlipoca/JUCE/build-release/tez_granular_test")
set_tests_properties([=[granular_voice_behaviour]=] PROPERTIES  _BACKTRACE_TRIPLES "/Users/rick/Documents/GitHub/Tezcatlipoca/JUCE/CMakeLists.txt;21;add_test;/Users/rick/Documents/GitHub/Tezcatlipoca/JUCE/CMakeLists.txt;0;")
add_test([=[processor_record_reverse_clear]=] "/Users/rick/Documents/GitHub/Tezcatlipoca/JUCE/build-release/tez_processor_test_artefacts/Release/tez_processor_test")
set_tests_properties([=[processor_record_reverse_clear]=] PROPERTIES  _BACKTRACE_TRIPLES "/Users/rick/Documents/GitHub/Tezcatlipoca/JUCE/CMakeLists.txt;31;add_test;/Users/rick/Documents/GitHub/Tezcatlipoca/JUCE/CMakeLists.txt;0;")
add_test([=[stretch_pitch_speed]=] "/Users/rick/Documents/GitHub/Tezcatlipoca/JUCE/build-release/tez_stretch_test")
set_tests_properties([=[stretch_pitch_speed]=] PROPERTIES  _BACKTRACE_TRIPLES "/Users/rick/Documents/GitHub/Tezcatlipoca/JUCE/CMakeLists.txt;33;add_test;/Users/rick/Documents/GitHub/Tezcatlipoca/JUCE/CMakeLists.txt;0;")
subdirs("juce")
