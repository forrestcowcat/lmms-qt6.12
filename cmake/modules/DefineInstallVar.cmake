# This functions forwards a variable to
# the install stage.
# Parameters:
#   CONTENT: Variable content.
#   NAME: Variable name.
# Options:
#   GENERATOR_EXPRESSION: Support generator expression for CONTENT.
function(DEFINE_INSTALL_VAR)
    set(options GENERATOR_EXPRESSION)
    set(oneValueArgs NAME )
    set(multiValueArgs CONTENT)
    cmake_parse_arguments(VAR "${options}" "${oneValueArgs}"
            "${multiValueArgs}" ${ARGN} )

    # CMake >= 3.25: install(CODE) takes generator expressions (CMP0087 is NEW), so the
    # temporary-file workaround for CMake < 3.14 is gone -- requested by Forrest Cowcat
    install(CODE "set(\"${VAR_NAME}\" \"${VAR_CONTENT}\")")
endfunction()
