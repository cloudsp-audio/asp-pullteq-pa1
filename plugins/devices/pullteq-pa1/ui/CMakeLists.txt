if(NOT TARGET juce::juce_audio_processors OR NOT TARGET juce::juce_gui_basics)
    message(FATAL_ERROR "pullteq_pa1_ui needs the JUCE targets; add JUCE before adding plugins/devices/pullteq-pa1/ui.")
endif()

# The repository that holds plugins/common/ (this one, or the framework submodule of a published plugin).
if(NOT DEFINED ANALOG_FRAMEWORK_DIR)
    get_filename_component(ANALOG_FRAMEWORK_DIR "${CMAKE_CURRENT_LIST_DIR}/../../../.." ABSOLUTE)
endif()

set(PULLTEQ_ASSET_DIR "${CMAKE_CURRENT_LIST_DIR}/../artwork/flat-minimal/svg")

juce_add_binary_data(pullteq_pa1_ui_art
    HEADER_NAME PullteqArtData.h
    NAMESPACE PullteqArtData
    SOURCES
        ${PULLTEQ_ASSET_DIR}/backplate.svg
        ${PULLTEQ_ASSET_DIR}/knob_primary.svg
        ${PULLTEQ_ASSET_DIR}/knob_param.svg
        ${PULLTEQ_ASSET_DIR}/knob_attenuation_select.svg
        ${PULLTEQ_ASSET_DIR}/knob_power.svg
        ${PULLTEQ_ASSET_DIR}/led_on.svg
        ${PULLTEQ_ASSET_DIR}/led_off.svg
        ${PULLTEQ_ASSET_DIR}/switch.svg
        ${CMAKE_CURRENT_LIST_DIR}/generated/loading_placeholder.png
        ${CMAKE_CURRENT_LIST_DIR}/generated/loading_placeholder.bmp)

add_subdirectory("${ANALOG_FRAMEWORK_DIR}/plugins/common/ui" analog_ui_shared)

add_library(pullteq_pa1_ui STATIC
    ParamLink.cpp
    EarlyLoadingCover.cpp
    LoadingPlaceholder.cpp
    PullteqArt.cpp
    PullteqControls.cpp
    PullteqFaceplate.cpp
    PullteqEditor.cpp)
set_target_properties(pullteq_pa1_ui pullteq_pa1_ui_art PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_include_directories(pullteq_pa1_ui PUBLIC
    "${CMAKE_CURRENT_LIST_DIR}"
    "${ANALOG_FRAMEWORK_DIR}/plugins/common/shell")
target_compile_features(pullteq_pa1_ui PUBLIC cxx_std_20)
# The JUCE modules compile into this library too: web view off keeps Linux free of GTK/WebKit.
target_compile_definitions(pullteq_pa1_ui PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=$<PLATFORM_ID:Linux> JUCE_LOAD_CURL_SYMBOLS_LAZILY=1 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(pullteq_pa1_ui
    PUBLIC
        juce::juce_audio_processors
        juce::juce_gui_basics
        analog_ui_shared
    PRIVATE
        pullteq_pa1_ui_art
        juce::juce_recommended_config_flags)
