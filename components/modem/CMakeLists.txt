idf_component_register(SRCS afsk.c hdlc.c fx25.c kiss.c INCLUDE_DIRS include)
# The modem runs all the time. Speed matters more than size here.
target_compile_options(${COMPONENT_LIB} PRIVATE -O2)
