#include "Unit.h"

using namespace eokas;

EOKAS_TEST_CASE(ascii) {
    Ascii digit('4');
    EOKAS_EXPECT(digit.isNumber());
    EOKAS_EXPECT(digit.isAlphaNumber());
    EOKAS_EXPECT(digit.isAlphaNumber_());
    EOKAS_EXPECT(!digit.isAlpha());
    EOKAS_EXPECT(!digit.isAlpha_());

    EOKAS_EXPECT(Ascii('A').isAscii());
    EOKAS_EXPECT(!Ascii(static_cast<char>(0x80)).isAscii());

    EOKAS_EXPECT(Ascii('a').isHex());
    EOKAS_EXPECT(Ascii('F').isHex());
    EOKAS_EXPECT(!Ascii('k').isHex());
    EOKAS_EXPECT(Ascii(' ').isSpace());
    EOKAS_EXPECT(!Ascii('\n').isSpace());
    EOKAS_EXPECT(Ascii('\n').isControl());
    EOKAS_EXPECT(Ascii('b').inRange('a', 'z'));
    EOKAS_EXPECT(!Ascii('b').inRange('A', 'Z'));
    EOKAS_EXPECT(Ascii(',').isPunct());
    EOKAS_EXPECT(!Ascii('y').isPunct());
    EOKAS_EXPECT(Ascii('_').isAlpha_());
    EOKAS_EXPECT(Ascii('_').isAlphaNumber_());
    return 0;
}
