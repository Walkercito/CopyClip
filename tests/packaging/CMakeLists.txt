# Shells recolour only the fill of a symbolic icon: a stroke stays dark and hides
# the tray icon on a dark panel. Fails on any stroke attribute or CSS property,
# in any letter case (CSS ignores it) and with any XML or CSS whitespace before
# its separator.
add_test(NAME symbolic_icon_fill_only
         COMMAND ${CMAKE_COMMAND} -E cat
                 ${PROJECT_SOURCE_DIR}/packaging/icons/dev.walkercito.CopyClip-symbolic.svg)
set_tests_properties(symbolic_icon_fill_only PROPERTIES FAIL_REGULAR_EXPRESSION
                                                        "[Ss][Tt][Rr][Oo][Kk][Ee][-a-zA-Z]*[ \t\r\n]*[=:]")
