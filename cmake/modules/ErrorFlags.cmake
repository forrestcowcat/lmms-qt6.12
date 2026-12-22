# Allow the user to control whether to treat warnings as errors
option(USE_WERROR "Treat compiler warnings as errors" OFF)

# No warning is hidden: LMMS's own code and the third-party code (SYSTEM targets) get the same
# warning level, and no warning is switched off. Before, third-party code was built with -w / /W0,
# LMMS's own with /W2 plus /wd4251 and /external:W0 on MSVC, and -Wno-array-bounds /
# -Wno-stringop-overread on GCC -- requested by Forrest Cowcat.
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
	set(COMPILE_ERROR_FLAGS
		"-Wall" # Enable most warnings by default
	)
	# Third-party code gets the same warnings, shown but not turned into errors by USE_WERROR
	# until they are fixed (planned for 02) -- requested by Forrest Cowcat
	set(THIRD_PARTY_COMPILE_ERROR_FLAGS ${COMPILE_ERROR_FLAGS})
	if(USE_WERROR)
		list(APPEND COMPILE_ERROR_FLAGS
			"-Werror" # Treat warnings as errors
		)
	endif()
elseif(MSVC)
	set(COMPILE_ERROR_FLAGS
		"/W3"
	)
	set(THIRD_PARTY_COMPILE_ERROR_FLAGS ${COMPILE_ERROR_FLAGS})
	if(USE_WERROR)
		list(APPEND COMPILE_ERROR_FLAGS
			"/WX" # Treat warnings as errors
		)
	endif()
endif()

# Add the flags to the whole directory tree. We use the third-party flags for
# targets whose SYSTEM property is true, and the normal flags otherwise.
add_compile_options("$<IF:$<BOOL:$<TARGET_PROPERTY:SYSTEM>>,${THIRD_PARTY_COMPILE_ERROR_FLAGS},${COMPILE_ERROR_FLAGS}>")
