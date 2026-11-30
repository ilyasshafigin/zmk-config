#ifndef ZMK_CONFIG_SHARED_UNIVERSAL_LAYOUT_H
#define ZMK_CONFIG_SHARED_UNIVERSAL_LAYOUT_H

#include <dt-bindings/zmk/keys.h>

// На основе раскладки Universal Layout Ortho
// Здесь в комментариях 'A|B' значит что символ 'A' в английской раскладке, 'B' в русской.

// Смещения и замены стандартной раскладки:
// O|Щ -> O|З
// P|З -> P|Х
// ''' (SQT|APOS) -> не используется

#define U_COMMA    LBKT            // '[' -> ','   shift: ';'   alt: ','   shift+alt: ';'
#define U_SEMI     LS(LBKT)        // '{' -> ';'                alt: ';'

#define U_DOT      RBKT            // ']' -> '.'   shift: ':'   alt: '.'   shift+alt: ':'
#define U_COLON    LS(RBKT)        // '}' -> ':'                alt: ':'

#define U_TILDE    SEMI            // ';' -> ~|ж   shift: ≈|Ж   alt: '»'   shift+alt: '→'
#define U_AMPS     COMMA           // ',' -> &|б   shift: &|Б   alt: '&'   shift+alt: '…'

#define U_LBKT     DOT             // '.' -> [|ю   shift: {|Ю   alt: '['   shift+alt: '{'
#define U_LBRC     LS(DOT)         // '>' -> {|Ю                alt: '{'

#define U_RBKT     FSLH            // '/' -> ]|э   shift: }|Э   alt: ']'   shift+alt: '}'
#define U_RBRC     LS(FSLH)        // '?' -> }|Э                alt: '}'

#define U_SQT      GRAVE           // '`' -> '''   shift: '"'   alt: '`'   shift+alt: '•'
#define U_DQT      LS(GRAVE)       // '~' -> '"'                alt: '•'
#define U_GRAVE    RA(GRAVE)       //     -> '`'   shift: '•'

#define U_FSLH     BSLH            // '\' -> '/'   shift: '|'   alt: '\'   shift+alt: '¦'
#define U_BSLH     RA(BSLH)        //     -> '\'   shift: '¦'
#define U_PIPE     LS(BSLH)        // '|' -> '|'                alt: '¦'
#define U_DPIPE    LS(RA(BSLH))    //     -> '¦'

#define U_EQUAL    EQUAL           // -> '='       shift: '+'   alt: '≠'   shift+alt: '±'
#define U_PLUS     PLUS            // -> '+'                    alt: '±'
#define U_MINUS    MINUS           // -> '-'       shift: '_'   alt: '–'   shift+alt: '—'
#define U_UNDER    UNDER           // -> '_'                    alt: '—'

// Физические клавиши цифрового ряда: base, shift, alt и shift+alt.
#define U_N1       N1              // '1'   '!'   '¹'   '¡'
#define U_N2       N2              // '2'   '@'   '²'   '½'
#define U_N3       N3              // '3'   '#'   '³'   '⅓'
#define U_N4       N4              // '4'   '$'   '⁴'   '¼'
#define U_N5       N5              // '5'   '%'   '‰'   '‰'
#define U_N6       N6              // '6'   '^'   'ˆ'   'ˆ'
#define U_N7       N7              // '7'   '?'   '¿'   '⁈'
#define U_N8       N8              // '8'   '*'   '∞'   '∞'
#define U_N9       N9              // '9'   '('   '‘'   '“'
#define U_N0       N0              // '0'   ')'   '’'   '”'

#define U_EXCL     LS(N1)          // -> '!'
#define U_AT       LS(N2)          // -> '@'
#define U_HASH     LS(N3)          // -> '#'
#define U_DLLR     LS(N4)          // -> '$'
#define U_PRCNT    LS(N5)          // -> '%'
#define U_CARET    LS(N6)          // -> '^'
#define U_QSTM     LS(N7)          // -> '?'
#define U_ASTRK    LS(N8)          // -> '*'
#define U_LPAR     LS(N9)          // -> '('
#define U_RPAR     LS(N0)          // -> ')'

//                  K                  -> k|л   shift: K|Л   alt: '=>'  shift+alt: '->'
#define U_ARROW    LS(RA(K))       // -> '->'
#define U_DARROW   RA(K)           // -> '=>'  shift: '->'

#define U_NBSP     RA(SPACE)       // No-break-space

#endif // ZMK_CONFIG_SHARED_UNIVERSAL_LAYOUT_H
