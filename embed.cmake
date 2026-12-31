set(out "// Genere par CMake, ne pas modifier\n")
foreach(pair
    "kKnobNum|img/Bardo_Knob_45x45_101pos.png"
    "kRotary8|img/Bardo_Knob_50x50_8pos.png"
    "kSwitchH|img/MB_SWITCH_3_58x68.png"
    "kFootSw|img/footsw.png"
    "kBoitier|img/Boitier2.png"
    "kLumpSander|img/LumpSander.png")
  string(REPLACE "|" ";" pair "${pair}")
  list(GET pair 0 sym)
  list(GET pair 1 file)
  file(READ "${CMAKE_CURRENT_LIST_DIR}/../FMR_Library/${file}" hex HEX)
  string(REGEX REPLACE "([0-9a-f][0-9a-f])" "0x\\1," bytes "${hex}")
  string(APPEND out "static const unsigned char ${sym}[] = {${bytes}};\n")
endforeach()
file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/mac_assets.h" "${out}")
