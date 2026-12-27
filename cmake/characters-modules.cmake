function(xv_add_character_service target)
  set(root "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../kernel/services/characters")
  target_sources(${target} PRIVATE FILE_SET character_modules TYPE CXX_MODULES
    BASE_DIRS "${root}" FILES "${root}/boundary/characters.cppm" "${root}/modules/storage/internal/api.cppm")
  target_sources(${target} PRIVATE "${root}/boundary/route_bindings.cpp" "${root}/modules/storage/strings.cpp")
endfunction()
