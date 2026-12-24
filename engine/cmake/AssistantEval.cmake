# hum_assistant_eval runs the in-app Assistant against a real local model on
# fixture patches and scores the end state (make assistant-eval). It is a
# developer tool: slow and not deterministic, so neither hum_tests nor
# make engine-check runs it.
if(TARGET hum_tests AND TARGET hum_host)
  add_executable(hum_assistant_eval
    tests/eval/EvalMain.cpp
    tests/eval/EvalRun.cpp
    tests/eval/EvalSuite.cpp
    tests/eval/EvalTrace.cpp
    tests/eval/EvalGrade.cpp
    tests/eval/EvalReport.cpp
    tests/eval/EvalRoute.cpp
    tests/eval/EvalQueue.cpp)
  target_include_directories(hum_assistant_eval PRIVATE tests)
  target_link_libraries(hum_assistant_eval PRIVATE hum_juce_modal hum_host)
  hum_link_video(hum_assistant_eval)
  target_compile_definitions(hum_assistant_eval PRIVATE
    JUCE_WEB_BROWSER=0
    HUM_REPO_ROOT="${CMAKE_CURRENT_SOURCE_DIR}/..")
  target_compile_features(hum_assistant_eval PRIVATE cxx_std_17)
  hum_warnings(hum_assistant_eval)
endif()
