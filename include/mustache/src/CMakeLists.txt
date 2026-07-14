set(MSTCH_SOURCES
  mstch.cpp
  render_context.cpp
  template_type.cpp
  token.cpp
  utils.cpp
  state/in_section.cpp
  state/outside_section.cpp
)

add_library(mstch STATIC ${MSTCH_SOURCES})

target_include_directories(mstch
  PUBLIC
  ${CMAKE_SOURCE_DIR}/include
  PRIVATE
  ${CMAKE_SOURCE_DIR}/include/mustache
  ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(mstch PRIVATE project_warnings)
