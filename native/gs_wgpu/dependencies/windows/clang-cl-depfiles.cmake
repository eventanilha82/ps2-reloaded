foreach(lang IN ITEMS C CXX)
  set(CMAKE_DEPFILE_FLAGS_${lang} "-clang:-MD -clang:-MT<DEP_TARGET> -clang:-MF<DEP_FILE>")
  unset(CMAKE_${lang}_DEPFILE_FORMAT)
endforeach()
