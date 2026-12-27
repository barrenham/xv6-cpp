function(xv_add_charset_codecs target)
  set(root "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../kernel/drivers/modules/charset")
  set(out "${CMAKE_CURRENT_BINARY_DIR}/charset")
  add_custom_command(OUTPUT "${out}/gb_tables.inc"
    COMMAND "${Python3_EXECUTABLE}" "${root}/generate_tables.py" "${out}/gb_tables.inc"
    DEPENDS "${root}/generate_tables.py"
    VERBATIM)
  add_custom_target(${target}_charset_tables DEPENDS "${out}/gb_tables.inc")
  add_dependencies(${target} ${target}_charset_tables)
  target_sources(${target} PRIVATE "${root}/codecs.cpp" "${out}/gb_tables.inc")
  target_include_directories(${target} PRIVATE "${out}")
endfunction()
