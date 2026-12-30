if(CONFIG_ERGONAUT_HOST_MORPH)
  target_sources(app PRIVATE src/host_morph.c src/host_set.c)
  target_include_directories(app PRIVATE include)
endif()
