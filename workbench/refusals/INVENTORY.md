# Inventory: every place where the weave says no, answers with something of its own, or keeps a copy

Runs: port = the port start of 2026-11-30 01:35 (by ExCorvus's hand); boot1 / boot2 = the two runs of the game
test of 01:31 (boot tool, plain and measuring). Counts are lines in each run's log. 'image+' = place in the
program file (port base 0x7FF61DC50000, boot base 0x140000000). SizeOfImage 0xb06d000.

## N1  [network]  getaddrinfo refused
counts: port 1 / boot1 1 / boot2 1
  port first at line 787: [offline] WS2_32.dll!getaddrinfo refused: the weave does not go online
  boot1 first at line 1001: [offline] WS2_32.dll!getaddrinfo refused: the weave does not go online
  boot2 first at line 2179: [offline] WS2_32.dll!getaddrinfo refused: the weave does not go online

## N2  [network]  HCInitialize refused
counts: port 1 / boot1 1 / boot2 1
  port first at line 792: [offline] libHttpClient.GDK.dll!HCInitialize refused: the weave does not go online
  boot1 first at line 1006: [offline] libHttpClient.GDK.dll!HCInitialize refused: the weave does not go online
  boot2 first at line 2185: [offline] libHttpClient.GDK.dll!HCInitialize refused: the weave does not go online

## N3  [network]  socket refused
counts: port 1 / boot1 0 / boot2 1
  port first at line 1104: [offline] WS2_32.dll!socket refused: the weave does not go online
  boot2 first at line 3740: [offline] WS2_32.dll!socket refused: the weave does not go online

## N4  [network]  WinHttpOpen refused
counts: port 1 / boot1 0 / boot2 0
  port first at line 1144: [offline] WINHTTP.dll!WinHttpOpen refused: the weave does not go online

## R1  [runtime]  provider {b884675d} answered E_NOINTERFACE
counts: port 1 / boot1 0 / boot2 0
  port first at line 1143: [xgameruntime] QueryApiImpl: provider {b884675d-b738-4a9c-815d-9a9a1e0c6c9b} interface {b884675d-b738-4a9c-815d-9a9a1e0c6c9b} - not measured with Windows' runtime yet, answered E_NOINTERFACE

## R2  [runtime]  a save container that is not there (no call back)
counts: port 1 / boot1 0 / boot2 0
  port first at line 988: [xgameruntime] XGameSave: container 'SettingsProfileSettings' asked for - not there (no call back)

## R3  [runtime]  a save piece that is not there (0x80830008)
counts: port 1 / boot1 0 / boot2 0
  port first at line 986: [xgameruntime] XGameSave: read: container 'Player' has no piece 'Save Game Header' - answered 0x80830008 (blob not found; the number is the public one, not measured)

## R4  [runtime]  the network part: the weave's own object in front of Windows' own
counts: port 1 / boot1 1 / boot2 1
  port first at line 24: [xgameruntime] QueryApiImpl: provider {37e56907-2f10-41e8-b72f-36edb185331a} interface {bf2346b2-39af-4658-b5ea-44713c7e83b3} - XNetworking: the weave's own object in front of Windows' own (the connection and the local port from Windows; questions about a server kept by the weave)
  boot1 first at line 166: [xgameruntime] QueryApiImpl: provider {37e56907-2f10-41e8-b72f-36edb185331a} interface {bf2346b2-39af-4658-b5ea-44713c7e83b3} - XNetworking: the weave's own object in front of Windows' own (the connection and the local port from Windows; questions about a server kept by the weave)
  boot2 first at line 166: [xgameruntime] QueryApiImpl: provider {37e56907-2f10-41e8-b72f-36edb185331a} interface {bf2346b2-39af-4658-b5ea-44713c7e83b3} - XNetworking: the weave's own object in front of Windows' own (the connection and the local port from Windows; questions about a server kept by the weave)

## C132  [command list]  method slot 132 not provided
counts: port 1 / boot1 1 / boot2 1
  port first at line 104: [d3d12_xs] command list: method slot 132 (offset 0x420) called - not provided yet, answered not implemented (returns to 00007FF6200C8BA4; arguments 0000000000700000 0000000000000000 0000000000000000 0000FFFFFFFFFF00 000000C265AFF6C0 00007FF800000F00)
    returns: image+0x2478ba4 x1
  boot1 first at line 258: [d3d12_xs] command list: method slot 132 (offset 0x420) called - not provided yet, answered not implemented (returns to 0000000142478BA4; arguments 0000000000700000 0000000000000000 0000000000000000 0000FFFFFFFFFF00 0000007BBDCFF1D0 00007FF800000F00)
    returns: image+0x2478ba4 x1
  boot2 first at line 278: [d3d12_xs] command list: method slot 132 (offset 0x420) called - not provided yet, answered not implemented (returns to 0000000142478BA4; arguments 0000000000700000 0000000000000000 0000000000000000 0000FFFFFFFFFF00 0000007FF8FFF5F0 00007FF800000F00)
    returns: image+0x2478ba4 x1

## C131  [command list]  method slot 131 not provided
counts: port 1 / boot1 1 / boot2 1
  port first at line 105: [d3d12_xs] command list: method slot 131 (offset 0x418) called - not provided yet, answered not implemented (returns to 00007FF6200C8BC5; arguments 000000000000C3C0 0000000080020000 0000000000000000 0000FFFFFFFFFF00 000000C265AFF6C0 00007FF800000F00)
    returns: image+0x2478bc5 x1
  boot1 first at line 259: [d3d12_xs] command list: method slot 131 (offset 0x418) called - not provided yet, answered not implemented (returns to 0000000142478BC5; arguments 000000000000C3C0 0000000080020000 0000000000000000 0000FFFFFFFFFF00 0000007BBDCFF1D0 00007FF800000F00)
    returns: image+0x2478bc5 x1
  boot2 first at line 279: [d3d12_xs] command list: method slot 131 (offset 0x418) called - not provided yet, answered not implemented (returns to 0000000142478BC5; arguments 000000000000C3C0 0000000080020000 0000000000000000 0000FFFFFFFFFF00 0000007FF8FFF5F0 00007FF800000F00)
    returns: image+0x2478bc5 x1

## C146  [command list]  method slot 146 not provided
counts: port 1 / boot1 1 / boot2 1
  port first at line 506: [d3d12_xs] command list: method slot 146 (offset 0x490) called - not provided yet, answered not implemented (returns to 00007FF61DC82113; arguments 0000000000000001 00000293133F6FE0 00000287064E5F40 00000293133E47C0 00007FF622CF624F 0000000000000000)
    returns: image+0x32113 x1
  boot1 first at line 666: [d3d12_xs] command list: method slot 146 (offset 0x490) called - not provided yet, answered not implemented (returns to 0000000140032113; arguments 0000000000000001 000001EBFBDF6FE0 0000022D43B61380 000001EBFBDE47C0 00000001450A624F 0000000000000000)
    returns: image+0x32113 x1
  boot2 first at line 1220: [d3d12_xs] command list: method slot 146 (offset 0x490) called - not provided yet, answered not implemented (returns to 0000000140032113; arguments 0000000000000001 000001C7BA9F6FE0 0000020967250360 000001C7BA9E47C0 00000001450A624F 0000000000000000)
    returns: image+0x32113 x1

## C142  [command list]  method slot 142 not provided
counts: port 1 / boot1 1 / boot2 1
  port first at line 603: [d3d12_xs] command list: method slot 142 (offset 0x470) called - not provided yet, answered not implemented (returns to 00007FF61DC829E9; arguments FFFFFFFFFFFFFFFF 7FFFFFFFFFFFFFFC 0000000000000000 0000000000000000 00000293133F6F40 0000000000000000)
    returns: image+0x329e9 x1
  boot1 first at line 797: [d3d12_xs] command list: method slot 142 (offset 0x470) called - not provided yet, answered not implemented (returns to 00000001400329E9; arguments FFFFFFFFFFFFFFFF 7FFFFFFFFFFFFFFC 0000007BBCBFD070 766F727020746F6E 000001EBFBDF6F40 6C20646E616D6D6F)
    returns: image+0x329e9 x1
  boot2 first at line 1637: [d3d12_xs] command list: method slot 142 (offset 0x470) called - not provided yet, answered not implemented (returns to 00000001400329E9; arguments FFFFFFFFFFFFFFFF 7FFFFFFFFFFFFFFC 0000000000000000 766F727020746F6E 000001C7BA9F6F40 6C20646E616D6D6F)
    returns: image+0x329e9 x1

## C126  [command list]  method slot 126 not provided
counts: port 1 / boot1 1 / boot2 1
  port first at line 599: [d3d12_xs] command list: method slot 126 (offset 0x3f0) called - not provided yet, answered not implemented (returns to 00007FF61DC8263E; arguments 0000000000000000 000000C265AFF750 00007FF8E4EC4068 0000000000000000 00000293133F6F40 0000000000000000)
    returns: image+0x3263e x1
  boot1 first at line 782: [d3d12_xs] command list: method slot 126 (offset 0x3f0) called - not provided yet, answered not implemented (returns to 000000014003263E; arguments 0000000000000000 0000007BBDCFF260 0000000000000000 766F727020746F6E 000001EBFBDF6F40 6C20646E616D6D6F)
    returns: image+0x3263e x1
  boot2 first at line 1595: [d3d12_xs] command list: method slot 126 (offset 0x3f0) called - not provided yet, answered not implemented (returns to 000000014003263E; arguments 0000000000000000 0000007FF8FFF680 0000000000000000 766F727020746F6E 000001C7BA9F6F40 6C20646E616D6D6F)
    returns: image+0x3263e x1

## C75  [command list]  method slot 75 not provided
counts: port 1 / boot1 1 / boot2 1
  port first at line 601: [d3d12_xs] command list: method slot 75 (offset 0x258) called - not provided yet, answered not implemented (returns to 00007FF61DC82820; arguments 0000000000000000 7FFFFFFFFFFFFFFC 0000000000000000 0000000000000000 00000293133F6F40 0000000000000000)
    returns: image+0x32820 x1
  boot1 first at line 790: [d3d12_xs] command list: method slot 75 (offset 0x258) called - not provided yet, answered not implemented (returns to 0000000140032820; arguments 0000000000000000 7FFFFFFFFFFFFFFC 0000000000000000 766F727020746F6E 000001EBFBDF6F40 6C20646E616D6D6F)
    returns: image+0x32820 x1
  boot2 first at line 1606: [d3d12_xs] command list: method slot 75 (offset 0x258) called - not provided yet, answered not implemented (returns to 0000000140032820; arguments 0000000000000000 7FFFFFFFFFFFFFFC 0000000000000000 766F727020746F6E 000001C7BA9F6F40 6C20646E616D6D6F)
    returns: image+0x32820 x1

## C74  [command list]  method slot 74 not provided
counts: port 1 / boot1 1 / boot2 1
  port first at line 503: [d3d12_xs] command list: method slot 74 (offset 0x250) called - not provided yet, answered not implemented (returns to 00007FF6200D4B12; arguments 000002D479610000 0000000000000007 0000000000000001 000000C200000001 000000C265AFFBAC 00000000523F2201)
    returns: image+0x2484b12 x1
  boot1 first at line 664: [d3d12_xs] command list: method slot 74 (offset 0x250) called - not provided yet, answered not implemented (returns to 0000000142484B12; arguments 0000022D13810000 0000000000000007 0000000000000001 0000007B00000001 0000007BBDCFF6BC 00000000C0F88301)
    returns: image+0x2484b12 x1
  boot2 first at line 1219: [d3d12_xs] command list: method slot 74 (offset 0x250) called - not provided yet, answered not implemented (returns to 0000000142484B12; arguments 000002094C350000 0000000000000007 0000000000000001 0000007F00000001 0000007FF8FFFADC 00000000D0272701)
    returns: image+0x2484b12 x1

## C72  [command list]  method slot 72 not provided
counts: port 1 / boot1 1 / boot2 1
  port first at line 502: [d3d12_xs] command list: method slot 72 (offset 0x240) called - not provided yet, answered not implemented (returns to 00007FF6200D2B37; arguments 0000029313396698 0000000000000000 0000000000000000 0000029300000001 00007FF6285937A8 0000000000000001)
    returns: image+0x2482b37 x1
  boot1 first at line 662: [d3d12_xs] command list: method slot 72 (offset 0x240) called - not provided yet, answered not implemented (returns to 0000000142482B37; arguments 000001EBFBD96698 0000000000000000 0000000000000000 000001EB00000001 000000014A9437A8 0000000000000001)
    returns: image+0x2482b37 x1
  boot2 first at line 1215: [d3d12_xs] command list: method slot 72 (offset 0x240) called - not provided yet, answered not implemented (returns to 0000000142482B37; arguments 000001C7BA996698 0000000000000000 0000000000000000 000001C700000001 000000014A9437A8 0000000000000001)
    returns: image+0x2482b37 x1

## C71  [command list]  method slot 71 not provided
counts: port 1 / boot1 1 / boot2 1
  port first at line 500: [d3d12_xs] command list: method slot 71 (offset 0x238) called - not provided yet, answered not implemented (returns to 00007FF622B246AA; arguments 000002D479610008 0000000000000000 0000000000000000 00007FF600000000 00000293133E47C0 0000000000000000)
    returns: image+0x4ed46aa x1
  boot1 first at line 660: [d3d12_xs] command list: method slot 71 (offset 0x238) called - not provided yet, answered not implemented (returns to 0000000144ED46AA; arguments 0000022D13810008 0000000000000000 0000000000000000 0000000100000000 000001EBFBDE47C0 0000000000000000)
    returns: image+0x4ed46aa x1
  boot2 first at line 1213: [d3d12_xs] command list: method slot 71 (offset 0x238) called - not provided yet, answered not implemented (returns to 0000000144ED46AA; arguments 000002094C350008 0000000000000000 0000000000000000 0000000100000000 000001C7BA9E47C0 0000000000000000)
    returns: image+0x4ed46aa x1

## C70  [command list]  method slot 70 not provided
counts: port 1 / boot1 1 / boot2 1
  port first at line 605: [d3d12_xs] command list: method slot 70 (offset 0x230) called - not provided yet, answered not implemented (returns to 00007FF61DC83396; arguments 00000287087E09C0 7FFFFFFFFFFFFFFC 0000000000000000 000000C265AFF688 00000293133F6F00 0000000000000000)
    returns: image+0x33396 x1
  boot1 first at line 800: [d3d12_xs] command list: method slot 70 (offset 0x230) called - not provided yet, answered not implemented (returns to 0000000140033396; arguments 000001DFF1120A00 7FFFFFFFFFFFFFFC 0000000000000000 0000007BBDCFF198 000001EBFBDF6F00 6C20646E616D6D6F)
    returns: image+0x33396 x1
  boot2 first at line 1644: [d3d12_xs] command list: method slot 70 (offset 0x230) called - not provided yet, answered not implemented (returns to 0000000140033396; arguments 0000000000000000 0000007FF8FFF388 0000000000000000 0000007FF8FFF5B8 000001C7BA9F6F00 6C20646E616D6D6F)
    returns: image+0x33396 x1

## C48  [command list]  method slot 48 not provided
counts: port 1 / boot1 1 / boot2 1
  port first at line 609: [d3d12_xs] command list: method slot 48 (offset 0x180) called - not provided yet, answered not implemented (returns to 00007FF61DC82966; arguments 0000000000000000 0000000000000001 000000C265AFF730 0000000000000001 00007FF8E4E77C1C 0000028708A40000)
    returns: image+0x32966 x1
  boot1 first at line 821: [d3d12_xs] command list: method slot 48 (offset 0x180) called - not provided yet, answered not implemented (returns to 0000000140032966; arguments 0000000000000000 0000000000000001 0000007BBDCFF240 0000000000000001 00007FF83D077C1C 000001DFF13E0000)
    returns: image+0x32966 x1
  boot2 first at line 1669: [d3d12_xs] command list: method slot 48 (offset 0x180) called - not provided yet, answered not implemented (returns to 0000000140032966; arguments 0000000000000000 0000000000000001 0000007FF8FFF660 0000000000000001 00007FF83D077C1C 000001BBA39C0000)
    returns: image+0x32966 x1

## C47  [command list]  method slot 47 not provided
counts: port 1 / boot1 1 / boot2 1
  port first at line 602: [d3d12_xs] command list: method slot 47 (offset 0x178) called - not provided yet, answered not implemented (returns to 00007FF61DC828BE; arguments 0000000000000000 7FFFFFFFFFFFFFFC 0000000000000000 0000000000000000 00000293133F6F40 0000000000000000)
    returns: image+0x328be x1
  boot1 first at line 795: [d3d12_xs] command list: method slot 47 (offset 0x178) called - not provided yet, answered not implemented (returns to 00000001400328BE; arguments 0000000000000000 7FFFFFFFFFFFFFFC 0000000000000000 766F727020746F6E 000001EBFBDF6F40 6C20646E616D6D6F)
    returns: image+0x328be x1
  boot2 first at line 1625: [d3d12_xs] command list: method slot 47 (offset 0x178) called - not provided yet, answered not implemented (returns to 00000001400328BE; arguments 0000000000000000 7FFFFFFFFFFFFFFC 0000000000000000 766F727020746F6E 000001C7BA9F6F40 6C20646E616D6D6F)
    returns: image+0x328be x1

## C44  [command list]  method slot 44 not provided
counts: port 1 / boot1 1 / boot2 1
  port first at line 606: [d3d12_xs] command list: method slot 44 (offset 0x160) called - not provided yet, answered not implemented (returns to 00007FF61DC82327; arguments 0000000000000000 000002D480B1FF80 0000000000000001 00004A6F4E6F9E3E 000003FFFFFDFFFF 000000C265AFF600)
    returns: image+0x32327 x1
  boot1 first at line 805: [d3d12_xs] command list: method slot 44 (offset 0x160) called - not provided yet, answered not implemented (returns to 0000000140032327; arguments 0000000000000000 0000022D38AAFF80 0000000000000001 0000F50F1FA716C7 000003FFFFFDFFFF 0000007BBDCFF110)
    returns: image+0x32327 x1
  boot2 first at line 1646: [d3d12_xs] command list: method slot 44 (offset 0x160) called - not provided yet, answered not implemented (returns to 0000000140032327; arguments 0000000000000000 000002095C1FFF80 0000000000000001 0000E3B8E2FCBAE6 000003FFFFFDFFFF 0000007FF8FFF530)
    returns: image+0x32327 x1

## Cxx  [command list]  any other command list slot not provided
counts: port 0 / boot1 0 / boot2 0

## V67  [device]  device method slot 67 not provided
counts: port 1 / boot1 1 / boot2 1
  port first at line 333: [d3d12_xs] device: method slot 67 (offset 0x218) called - not provided yet, answered not implemented (returns to 00007FF6200D00DB; arguments 00000293131B4898 00007FF623E306B8 000000C2643CD748 0000000000000010 000002870E8012B0 9D7EBDD39EC562C5)
    returns: image+0x24800db x1
  boot1 first at line 491: [d3d12_xs] device: method slot 67 (offset 0x218) called - not provided yet, answered not implemented (returns to 00000001424800DB; arguments 000001EBFBBB46B8 00000001461E06B8 0000007BBC2CD858 0000000000000010 000001DFF7201FC0 E532998F1D8B35F4)
    returns: image+0x24800db x1
  boot2 first at line 607: [d3d12_xs] device: method slot 67 (offset 0x218) called - not provided yet, answered not implemented (returns to 00000001424800DB; arguments 000001C7BA7B46B8 00000001461E06B8 0000007FF73CDBA8 0000000000000010 000001BBA983DF00 E532998F1D8B35F4)
    returns: image+0x24800db x1

## V57  [device]  device method slot 57 not provided
counts: port 1 / boot1 1 / boot2 1
  port first at line 385: [d3d12_xs] device: method slot 57 (offset 0x1c8) called - not provided yet, answered not implemented (returns to 00007FF6200C757E; arguments 0000029313B3C110 00007FF623E306B8 000000C263EFFA08 00000293132D1890 00000000005E302C 00000293132D1B50)
    returns: image+0x247757e x1
  boot1 first at line 544: [d3d12_xs] device: method slot 57 (offset 0x1c8) called - not provided yet, answered not implemented (returns to 000000014247757E; arguments 000001EBFC53C110 00000001461E06B8 0000007BBC2FF8F8 000001EBFBCD1890 0000007BBC2FF8E8 000001EBFBCD1B50)
    returns: image+0x247757e x1
  boot2 first at line 757: [d3d12_xs] device: method slot 57 (offset 0x1c8) called - not provided yet, answered not implemented (returns to 000000014247757E; arguments 000001C7BD83F170 00000001461E06B8 0000007FF77FF8D8 000001C7BA8D1890 0000007FF77FF8C8 000001C7BA8D1BC0)
    returns: image+0x247757e x1

## Vxx  [device]  any other device slot not provided
counts: port 0 / boot1 0 / boot2 0

## V62  [device]  a compute pipeline of the program's own shader - not covered yet
counts: port 1 / boot1 1 / boot2 1
  port first at line 380: [d3d12_xs] device slot 62 (returns to 00007FF6200CFE6D = C:\whiwhi-alpha\game\game_scarlett_master.exe +0x247fe6d): a compute pipeline of a console shader (1460 bytes, arguments 3 and 4: 0000000000000000 0000000000000000) - not covered yet, answered not implemented
    returns: image+0x247fe6d x1
  boot1 first at line 538: [d3d12_xs] device slot 62 (returns to 000000014247FE6D = a place in no loaded library +0x0): a compute pipeline of a console shader (1376 bytes, arguments 3 and 4: 0000000000000000 0000000000000000) - not covered yet, answered not implemented
    returns: image+0x247fe6d x1
  boot2 first at line 691: [d3d12_xs] device slot 62 (returns to 000000014247FE6D = a place in no loaded library +0x0): a compute pipeline of a console shader (1564 bytes, arguments 3 and 4: 0000000000000000 0000000000000000) - not covered yet, answered not implemented
    returns: image+0x247fe6d x1

## V62t  [device]  the program's own compute shader handed unchanged to the PC device as a test
counts: port 3 / boot1 3 / boot2 3
  port first at line 382: [d3d12_xs] device slot 62: a console compute shader (1520 bytes) handed unchanged to the PC device, as a test only: answered 0x80004005, no object
  boot1 first at line 540: [d3d12_xs] device slot 62: a console compute shader (1564 bytes) handed unchanged to the PC device, as a test only: answered 0x80004005, no object
  boot2 first at line 694: [d3d12_xs] device slot 62: a console compute shader (1520 bytes) handed unchanged to the PC device, as a test only: answered 0x80004005, no object

## VNOPSO  [command list]  a dispatch with no pipeline set - NOT DRAWN
counts: port 8 / boot1 0 / boot2 0
  port first at line 992: [d3d12_xs] command list: a dispatch asked with no pipeline state set (time 1) - NOT DRAWN

## V41  [device]  a command signature of a type the PC device does not have - kept as a description
counts: port 1 / boot1 1 / boot2 1
  port first at line 285: [d3d12_xs] device slot 41: command signature with argument type 105 (stride 12, 1 arguments) - a type the PC device does not have. Kept as a description only: executing it draws nothing until the type is understood, and says so
  boot1 first at line 439: [d3d12_xs] device slot 41: command signature with argument type 105 (stride 12, 1 arguments) - a type the PC device does not have. Kept as a description only: executing it draws nothing until the type is understood, and says so
  boot2 first at line 510: [d3d12_xs] device slot 41: command signature with argument type 105 (stride 12, 1 arguments) - a type the PC device does not have. Kept as a description only: executing it draws nothing until the type is understood, and says so

## V70b  [device]  a buffer view not on whole elements - no view made
counts: port 2 / boot1 2 / boot2 2
  port first at line 492: [d3d12_xs] device slot 70: the buffer at 0x29366bc6200 lies 0x6200 bytes after a 64 KiB boundary, not a whole number of elements (2048 bytes) - no view made
  boot1 first at line 652: [d3d12_xs] device slot 70: the buffer at 0x1ec4f5c6200 lies 0x6200 bytes after a 64 KiB boundary, not a whole number of elements (2048 bytes) - no view made
  boot2 first at line 1205: [d3d12_xs] device slot 70: the buffer at 0x1c80e1c6200 lies 0x6200 bytes after a 64 KiB boundary, not a whole number of elements (2048 bytes) - no view made

## V48  [device]  queue description: numbers not understood, not applied
counts: port 4 / boot1 4 / boot2 4
  port first at line 88: [d3d12_xs] device slot 48: description {2, 0, 1, 0} -> a PC queue of type 2, priority 0, wrapped (the third and fourth numbers are not understood and not applied)
  boot1 first at line 244: [d3d12_xs] device slot 48: description {2, 0, 1, 0} -> a PC queue of type 2, priority 0, wrapped (the third and fourth numbers are not understood and not applied)
  boot2 first at line 264: [d3d12_xs] device slot 48: description {2, 0, 1, 0} -> a PC queue of type 2, priority 0, wrapped (the third and fourth numbers are not understood and not applied)

## V73  [device]  command list description: numbers not understood, not applied
counts: port 6 / boot1 6 / boot2 6
  port first at line 103: [d3d12_xs] device slot 73: description {0, 2, 1, 0} -> a PC command list of type 0, wrapped (the other three numbers are not understood and not applied)
  boot1 first at line 257: [d3d12_xs] device slot 73: description {0, 2, 1, 0} -> a PC command list of type 0, wrapped (the other three numbers are not understood and not applied)
  boot2 first at line 277: [d3d12_xs] device slot 73: description {0, 2, 1, 0} -> a PC command list of type 0, wrapped (the other three numbers are not understood and not applied)

## V133f  [device]  resource flag bits that are console-only - not applied
counts: port 8 / boot1 4 / boot2 6
  port first at line 125: [d3d12_xs] device slot 133: resource flag bits 0x20000 are console-only; they are not understood and not applied
  boot1 first at line 279: [d3d12_xs] device slot 133: resource flag bits 0x20000 are console-only; they are not understood and not applied
  boot2 first at line 301: [d3d12_xs] device slot 133: resource flag bits 0x20000 are console-only; they are not understood and not applied

## A9  [command allocator]  the program's function for command memory - kept on record, never called
counts: port 1 / boot1 1 / boot2 1
  port first at line 497: [d3d12_xs] command allocator slot 9: the image names its function 00007FF6231ADF10 (context 00000293133E47C0) for command-buffer memory - kept on record and never called: commands are recorded by the PC list in the PC device's memory
  boot1 first at line 657: [d3d12_xs] command allocator slot 9: the image names its function 000000014555DF10 (context 000001EBFBDE47C0) for command-buffer memory - kept on record and never called: commands are recorded by the PC list in the PC device's memory
  boot2 first at line 1210: [d3d12_xs] command allocator slot 9: the image names its function 000000014555DF10 (context 000001C7BA9E47C0) for command-buffer memory - kept on record and never called: commands are recorded by the PC list in the PC device's memory

## Q35  [queue]  submit: frame token and last argument not used
counts: port 6 / boot1 6 / boot2 6
  port first at line 505: [d3d12_xs] queue slot 35: 1 command list(s) submitted to the PC queue (0 of them closed here first); frame token 116 and last argument 0 not used
  boot1 first at line 665: [d3d12_xs] queue slot 35: 1 command list(s) submitted to the PC queue (0 of them closed here first); frame token 112 and last argument 0 not used
  boot2 first at line 1218: [d3d12_xs] queue slot 35: 1 command list(s) submitted to the PC queue (0 of them closed here first); frame token 170 and last argument 0 not used

## Q31  [queue]  page mappings recorded, nothing reads them
counts: port 1 / boot1 1 / boot2 1
  port first at line 784: [d3d12_xs] queue slot 31 CopyPageMappingsBatchX: recorded - 1 pages of the view now show pool pages. Nothing reads this record yet (views from raw descriptor words and translated shaders will)
  boot1 first at line 999: [d3d12_xs] queue slot 31 CopyPageMappingsBatchX: recorded - 1 pages of the view now show pool pages. Nothing reads this record yet (views from raw descriptor words and translated shaders will)
  boot2 first at line 2174: [d3d12_xs] queue slot 31 CopyPageMappingsBatchX: recorded - 1 pages of the view now show pool pages. Nothing reads this record yet (views from raw descriptor words and translated shaders will)

## VCVM  [device]  ConfigureVirtualMemoryX answered success (the driver manages)
counts: port 1 / boot1 1 / boot2 1
  port first at line 17: [d3d12_xs] D3D12ConfigureVirtualMemoryX: block dwords 0x0 0x4 (on a PC the driver manages virtual memory; answered success)
  boot1 first at line 143: [d3d12_xs] D3D12ConfigureVirtualMemoryX: block dwords 0x0 0x4 (on a PC the driver manages virtual memory; answered success)
  boot2 first at line 143: [d3d12_xs] D3D12ConfigureVirtualMemoryX: block dwords 0x0 0x4 (on a PC the driver manages virtual memory; answered success)

## V14  [device]  a descriptor heap's memory held by the memory library in no region
counts: port 1 / boot1 1 / boot2 1
  port first at line 131: [d3d12_xs] device slot 14: the heap's address 0x2d47ffe0000 is Windows memory type 0x40000 (private 0x20000, mapped 0x40000), state 0x1000, protect 0x4; held by the memory library in no region
  boot1 first at line 285: [d3d12_xs] device slot 14: the heap's address 0x22d37f70000 is Windows memory type 0x40000 (private 0x20000, mapped 0x40000), state 0x1000, protect 0x4; held by the memory library in no region
  boot2 first at line 307: [d3d12_xs] device slot 14: the heap's address 0x2095b6c0000 is Windows memory type 0x40000 (private 0x20000, mapped 0x40000), state 0x1000, protect 0x4; held by the memory library in no region

## V25  [device]  a texture's size given in the weave's untiled layout
counts: port 12 / boot1 12 / boot2 12
  port first at line 144: [d3d12_xs] device slot 25: a texture of dimension 3, 3840 x 2160 x 1, 1 mips, format 28, layout number 0x0, flags 0x300005 takes 33177600 bytes in the weave's untiled layout (alignment 0x10000)
  boot1 first at line 298: [d3d12_xs] device slot 25: a texture of dimension 3, 3840 x 2160 x 1, 1 mips, format 28, layout number 0x0, flags 0x300005 takes 33177600 bytes in the weave's untiled layout (alignment 0x10000)
  boot2 first at line 320: [d3d12_xs] device slot 25: a texture of dimension 3, 3840 x 2160 x 1, 1 mips, format 28, layout number 0x0, flags 0x300005 takes 33177600 bytes in the weave's untiled layout (alignment 0x10000)

## V127  [device]  a drawing surface made on the PC and its memory also asked of XMemAlloc (held twice)
counts: port 2 / boot1 2 / boot2 2
  port first at line 147: [d3d12_xs] device slot 127: a real PC surface was created and wrapped; 33177600 bytes were asked of XMemAlloc for it as the console's library does (answered 0x2d48b920000) - the pixels are in the PC device's memory, nothing is stored in that block
  boot1 first at line 301: [d3d12_xs] device slot 127: a real PC surface was created and wrapped; 33177600 bytes were asked of XMemAlloc for it as the console's library does (answered 0x22d46840000) - the pixels are in the PC device's memory, nothing is stored in that block
  boot2 first at line 323: [d3d12_xs] device slot 127: a real PC surface was created and wrapped; 33177600 bytes were asked of XMemAlloc for it as the console's library does (answered 0x20967f90000) - the pixels are in the PC device's memory, nothing is stored in that block

## PRES  [present]  the program's surface copied into a swap chain at every present
counts: port 11 / boot1 10 / boot2 12
  port first at line 543: [d3d12_xs] PresentX: a swap chain of 3840 x 2160, format 28, is on the image's window; the image's surface is copied into it at every present
    variant x1: [d#d#_xs] PresentX: a swap chain of # x #, format #, is on the image's window; the image's surface is copied into it at every present
    variant x10: [d#d#_xs] PresentX: frame token # - the image's surface (# x #) copied and presented to the window when the program presented it, #; # frame(s) presented so far; the window is visible (its thread #, t
  boot1 first at line 702: [d3d12_xs] PresentX: a swap chain of 3840 x 2160, format 28, is on the image's window; the image's surface is copied into it at every present
    variant x1: [d#d#_xs] PresentX: a swap chain of # x #, format #, is on the image's window; the image's surface is copied into it at every present
    variant x9: [d#d#_xs] PresentX: frame token # - the image's surface (# x #) copied and presented to the window when the program presented it, #; # frame(s) presented so far; the window is visible (its thread #, t
  boot2 first at line 1274: [d3d12_xs] PresentX: a swap chain of 3840 x 2160, format 28, is on the image's window; the image's surface is copied into it at every present
    variant x1: [d#d#_xs] PresentX: a swap chain of # x #, format #, is on the image's window; the image's surface is copied into it at every present
    variant x11: [d#d#_xs] PresentX: frame token # - the image's surface (# x #) copied and presented to the window when the program presented it, #; # frame(s) presented so far; the window is visible (its thread #, t

## FRAME  [present]  the frame clock is the weave's own
counts: port 3 / boot1 3 / boot2 3
  port first at line 121: [d3d12_xs] SetFrameIntervalX: output 0x0, interval 33333 microseconds, period 3, flags 0x0 - the weave's frame clock runs at this interval
  boot1 first at line 275: [d3d12_xs] SetFrameIntervalX: output 0x0, interval 33333 microseconds, period 3, flags 0x0 - the weave's frame clock runs at this interval
  boot2 first at line 294: [d3d12_xs] SetFrameIntervalX: output 0x0, interval 33333 microseconds, period 3, flags 0x0 - the weave's frame clock runs at this interval

## S30  [storage]  storage queue method +0x30 not recognised
counts: port 6 / boot1 6 / boot2 6
  port first at line 312: [xcrdapi] queue method +0x30 called with (0x120, 0x7ffffffffffffffc, 0x0), returns to 00007FF61DD38950 - not recognised, answered not implemented
    returns: image+0xe8950 x6
  boot1 first at line 468: [xcrdapi] queue method +0x30 called with (0x120, 0x7ffffffffffffffc, 0x0), returns to 00000001400E8950 - not recognised, answered not implemented
    returns: image+0xe8950 x6
    variant x5: [xcrdapi] queue method +# called with (#, #, #), returns to # - not recognised, answered not implemented
    variant x1: [d#d#_xs] [xcrdapi] queue method +# called with (#, #, #), returns to # - not recognised, answered not implemented
  boot2 first at line 555: [xcrdapi] queue method +0x30 called with (0x1bba3740ac0, 0x7ffffffffffffffc, 0x0), returns to 00000001400E8950 - not recognised, answered not implemented
    returns: image+0xe8950 x6

## Sxx  [storage]  any other storage method not recognised
counts: port 0 / boot1 0 / boot2 0

## SSTG  [storage]  SetStagingBufferSize answered success (no staging buffer)
counts: port 1 / boot1 1 / boot2 1
  port first at line 31: [xcrdapi] SetStagingBufferSize: 33554432 bytes - no staging buffer on a PC (reads go straight into the destination); answered success
  boot1 first at line 173: [xcrdapi] SetStagingBufferSize: 33554432 bytes - no staging buffer on a PC (reads go straight into the destination); answered success
  boot2 first at line 179: [xcrdapi] SetStagingBufferSize: 33554432 bytes - no staging buffer on a PC (reads go straight into the destination); answered success

## SFAC  [storage]  the storage factory is the weave's own
counts: port 1 / boot1 1 / boot2 1
  port first at line 30: [xcrdapi] DStorageGetFactory: riid {62959d11-d45f-4884-a0a3-f7862ea243ae} (the console factory IID the image asks for) - answering with our own factory (console vtable layout)
  boot1 first at line 172: [xcrdapi] DStorageGetFactory: riid {62959d11-d45f-4884-a0a3-f7862ea243ae} (the console factory IID the image asks for) - answering with our own factory (console vtable layout)
  boot2 first at line 178: [xcrdapi] DStorageGetFactory: riid {62959d11-d45f-4884-a0a3-f7862ea243ae} (the console factory IID the image asks for) - answering with our own factory (console vtable layout)

## TSWZ  [textures]  XGSuggestSwizzleMode answered rows (0x100)
counts: port 10 / boot1 10 / boot2 10
  port first at line 302: [xg_xs] XGSuggestSwizzleMode (returns to 00007FF622B1CCA7): type 3, 256 x 128 x 1, 1 mips, format code 61, 1 samples, layout number 0x100, flags 0x300000 - answered 0x100 (rows); the field held 0x0 before (call 1)
    returns: image+0x4eccca7 x10
  boot1 first at line 458: [xg_xs] XGSuggestSwizzleMode (returns to 0000000144ECCCA7): type 3, 256 x 128 x 1, 1 mips, format code 61, 1 samples, layout number 0x100, flags 0x300000 - answered 0x100 (rows); the field held 0x0 before (call 1)
    returns: image+0x4eccca7 x10
  boot2 first at line 534: [xg_xs] XGSuggestSwizzleMode (returns to 0000000144ECCCA7): type 3, 256 x 128 x 1, 1 mips, format code 61, 1 samples, layout number 0x100, flags 0x300000 - answered 0x100 (rows); the field held 0x0 before (call 1)
    returns: image+0x4eccca7 x10

## TX50  [textures]  the texture object's method +0x50 not provided
counts: port 1 / boot1 1 / boot2 1
  port first at line 800: [xg_xs] the texture object's method at offset 0x50 was called (returns to 00007FF61DF94287; arguments 000000C263EFDFA8 000000C263EFDFC8 000000C263EFDFB8) - not provided, answered not implemented [texture 512 x 512, format code 71]
    returns: image+0x344287 x1
  boot1 first at line 1023: [xg_xs] the texture object's method at offset 0x50 was called (returns to 0000000140344287; arguments 0000007BBC2FDE98 0000007BBC2FDEB8 0000007BBC2FDEA8) - not provided, answered not implemented [texture 512 x 512, format code 71]
    returns: image+0x344287 x1
  boot2 first at line 2292: [xg_xs] the texture object's method at offset 0x50 was called (returns to 0000000140344287; arguments 0000007FF73FE1E8 0000007FF73FE208 0000007FF73FE1F8) - not provided, answered not implemented [texture 512 x 512, format code 71]
    returns: image+0x344287 x1

## TXxx  [textures]  any other XG method not provided
counts: port 0 / boot1 0 / boot2 0

## TF4  [textures]  file texture views of type 4 not answered
counts: port 9 / boot1 8 / boot2 8
  port first at line 888: [d3d12_xs] [file textures] a view not answered: a texture of type 4 (only two-dimensional ones, type 3, were proven)
    variant x1: [d#d#_xs] [file textures] a view not answered: a texture of type # (only two-dimensional ones, type #, were proven)
    variant x4: [d#d#_xs] device slot #: a texture view (block A type #) - not answered (the reason is said once in a [file textures] line)
    variant x4: [d#d#_xs] [file textures]   not answered, # time(s): a texture of type # (only two-dimensional ones, type #, were proven)
  boot1 first at line 1141: [d3d12_xs] [file textures] a view not answered: a texture of type 4 (only two-dimensional ones, type 3, were proven)
    variant x1: [d#d#_xs] [file textures] a view not answered: a texture of type # (only two-dimensional ones, type #, were proven)
    variant x4: [d#d#_xs] device slot #: a texture view (block A type #) - not answered (the reason is said once in a [file textures] line)
    variant x3: [d#d#_xs] [file textures]   not answered, # time(s): a texture of type # (only two-dimensional ones, type #, were proven)
  boot2 first at line 4707: [d3d12_xs] [file textures] a view not answered: a texture of type 4 (only two-dimensional ones, type 3, were proven)
    variant x1: [d#d#_xs] [file textures] a view not answered: a texture of type # (only two-dimensional ones, type #, were proven)
    variant x4: [d#d#_xs] device slot #: a texture view (block A type #) - not answered (the reason is said once in a [file textures] line)
    variant x3: [d#d#_xs] [file textures]   not answered, # time(s): a texture of type # (only two-dimensional ones, type #, were proven)

## TFARR  [textures]  file texture views of arrays and cubes not answered
counts: port 18 / boot1 10 / boot2 10
  port first at line 900: [d3d12_xs] [file textures] a view not answered: a two-dimensional texture of 53 slices (arrays and cubes were not proven)
    variant x7: [d#d#_xs] [file textures] a view not answered: a two-dimensional texture of # slices (arrays and cubes were not proven)
    variant x11: [d#d#_xs] [file textures]   not answered, # time(s): a two-dimensional texture of # slices (arrays and cubes were not proven)
  boot1 first at line 1156: [d3d12_xs] [file textures] a view not answered: a two-dimensional texture of 53 slices (arrays and cubes were not proven)
    variant x6: [d#d#_xs] [file textures] a view not answered: a two-dimensional texture of # slices (arrays and cubes were not proven)
    variant x4: [d#d#_xs] [file textures]   not answered, # time(s): a two-dimensional texture of # slices (arrays and cubes were not proven)
  boot2 first at line 4767: [d3d12_xs] [file textures] a view not answered: a two-dimensional texture of 53 slices (arrays and cubes were not proven)
    variant x6: [d#d#_xs] [file textures] a view not answered: a two-dimensional texture of # slices (arrays and cubes were not proven)
    variant x4: [d#d#_xs] [file textures]   not answered, # time(s): a two-dimensional texture of # slices (arrays and cubes were not proven)

## TFLEV  [textures]  a file texture whose levels are counted differently - not answered
counts: port 2 / boot1 0 / boot2 0
  port first at line 1091: [d3d12_xs] [file textures] a view not answered: a texture whose levels the address library and the PC device count differently (512 x 1056, format 98, level 4)
    variant x1: [d#d#_xs] [file textures] a view not answered: a texture whose levels the address library and the PC device count differently (# x #, format #, level #)
    variant x1: [d#d#_xs] [file textures]   not answered, # time(s): a texture whose levels the address library and the PC device count differently (# x #, format #, level #)

## TFCOPY  [textures]  file textures made as PC textures (rows on the PC's card)
counts: port 6 / boot1 5 / boot2 5
  port first at line 479: [d3d12_xs] [file textures] so far: 16 texture view(s) asked, 16 answered (16 PC texture(s) made, 0 taken again), 37948 bytes in rows on the PC's card; finding the bytes 0.000 s, putting them into rows 0.000 s, the PC's card 0.079 s; pages the image took away under a texture made here 0, pages shown anew under one 0; of the answered, 16 were views of textures the image made itself (16 PC texture(s)
  boot1 first at line 639: [d3d12_xs] [file textures] so far: 16 texture view(s) asked, 16 answered (16 PC texture(s) made, 0 taken again), 37948 bytes in rows on the PC's card; finding the bytes 0.000 s, putting them into rows 0.000 s, the PC's card 0.078 s; pages the image took away under a texture made here 0, pages shown anew under one 0; of the answered, 16 were views of textures the image made itself (16 PC texture(s)
  boot2 first at line 1183: [d3d12_xs] [file textures] so far: 16 texture view(s) asked, 16 answered (16 PC texture(s) made, 0 taken again), 37948 bytes in rows on the PC's card; finding the bytes 0.000 s, putting them into rows 0.000 s, the PC's card 0.086 s; pages the image took away under a texture made here 0, pages shown anew under one 0; of the answered, 16 were views of textures the image made itself (16 PC texture(s)

## TDUAV  [textures]  a depth texture marked writable by compute - made as depth only
counts: port 8 / boot1 0 / boot2 8
  port first at line 1061: [d3d12_xs] device slot 133: the texture at 0x293beb30000 (768 x 768 x 6, format 53) is marked 'depth target' and 'writable by compute'; a PC has no such texture, so it is made as a depth target and the other mark is remembered (first state 0x3 passed on as named)
  boot2 first at line 9624: [d3d12_xs] device slot 133: the texture at 0x1c866130000 (768 x 768 x 6, format 53) is marked 'depth target' and 'writable by compute'; a PC has no such texture, so it is made as a depth target and the other mark is remembered (first state 0x3 passed on as named)

## TUAV0  [textures]  a writable view of that depth texture - made of no resource
counts: port 13 / boot1 0 / boot2 13
  port first at line 1069: [d3d12_xs] device slot 19: A WRITABLE VIEW IS ASKED of a depth texture the image marked 'writable by compute' (at the image's 0x293beb30000; view format 56, kind 5; the 1. time; returns to 00007FF61F297616). The PC cannot give it on this texture: the view is made of no resource, writes through it are NOT done
    returns: image+0x1647616 x13
  boot2 first at line 9632: [d3d12_xs] device slot 19: A WRITABLE VIEW IS ASKED of a depth texture the image marked 'writable by compute' (at the image's 0x1c866130000; view format 56, kind 5; the 1. time; returns to 0000000141647616). The PC cannot give it on this texture: the view is made of no resource, writes through it are NOT done
    returns: image+0x1647616 x13

## TIMP  [textures]  the driver did not take over the program's memory for a texture in rows - a PC texture instead
counts: port 6 / boot1 0 / boot2 0
  port first at line 1107: 22f4:err:vkd3d_import_image_memory: vkd3d-xbox: the driver did not take over memory 000002911E1B0000 (8294400 bytes), hr 0x8007000e.
    variant x3: #f#:err:vkd#d_import_image_memory: vkd#d-xbox: the driver did not take over memory # (# bytes), hr #.
    variant x3: [d#d#_xs] device slot #: the PC device refused the texture in rows at # (# x #, format #, initial layout #): # - a PC texture of its own instead

## TSTAND  [textures]  a real PC texture stands for the one the program placed (a copy)
counts: port 7 / boot1 7 / boot2 7
  port first at line 470: [d3d12_xs] device slot 133: a real PC texture stands for the one the image placed at 0x29366be0000; its pixels are in the PC device's memory, not at that address
  boot1 first at line 630: [d3d12_xs] device slot 133: a real PC texture stands for the one the image placed at 0x1ec4f5e0000; its pixels are in the PC device's memory, not at that address
  boot2 first at line 1172: [d3d12_xs] device slot 133: a real PC texture stands for the one the image placed at 0x1c80e1e0000; its pixels are in the PC device's memory, not at that address

## TLAY  [textures]  a console tiling number - the PC texture gets its own layout
counts: port 3 / boot1 3 / boot2 3
  port first at line 568: [d3d12_xs] device slot 133: texture layout number 0x102 is a console tiling number; the PC texture gets the PC device's own layout
  boot1 first at line 732: [d3d12_xs] device slot 133: texture layout number 0x102 is a console tiling number; the PC texture gets the PC device's own layout
  boot2 first at line 1362: [d3d12_xs] device slot 133: texture layout number 0x102 is a console tiling number; the PC texture gets the PC device's own layout

## TMAP  [textures]  Map refused for a texture whose pixels are not in the program's memory
counts: port 1 / boot1 0 / boot2 0
  port first at line 1117: [d3d12_xs] resource: Map asked for the texture the image placed at 0x293dabdf000 (subresource 0, range 0..0, returns to 00007FF622D71894; the texture: dimension 3, 256 x 1 x 1, 1 mips, format 2, flags 0x0) - its pixels are not in memory the image can read; refused
    returns: image+0x5121894 x1

## PTOPO  [pipelines]  a pipeline description names primitive topology type 19
counts: port 3 / boot1 3 / boot2 3
  port first at line 614: [d3d12_xs] device slot 86: a pipeline description names primitive topology type 19, subobject types 0 1 2 3 4 5 8 9 10 21 17 12 14 15 16, returns to 00007FF6200C9A8D (1 so far with type 19)
    returns: image+0x2479a8d x3
  boot1 first at line 851: [d3d12_xs] device slot 86: a pipeline description names primitive topology type 19, subobject types 0 1 2 3 4 5 8 9 10 21 17 12 14 15 16, returns to 0000000142479A8D (1 so far with type 19)
    returns: image+0x2479a8d x3
  boot2 first at line 1658: [d3d12_xs] device slot 86: a pipeline description names primitive topology type 19, subobject types 0 1 2 3 4 5 8 9 10 21 17 12 14 15 16, returns to 0000000142479A8D (1 so far with type 19)
    returns: image+0x2479a8d x3

## PIPE  [pipelines]  a reason a pipeline was not made (one item per reason, below)
counts: port 64 / boot1 53 / boot2 64
  port first at line 292: [d3d12_xs] device slot 86: a new reason a pipeline was not made: vertex shader: s9 holds an address the PC gives as a binding and is read as a number (by SOP2 16)
    variant x1: [d#d#_xs] device slot #: a new reason a pipeline was not made: vertex shader: s# holds an address the PC gives as a binding and is read as a number (by SOP# #)
    variant x1: [d#d#_xs] device slot #: a new reason a pipeline was not made: the stream's root signature was not created by the program's own code
    variant x1: [d#d#_xs] device slot #: a new reason a pipeline was not made: pixel shader: not written: a texel read whose values go to an instruction the pass cannot type
    variant x1: [d#d#_xs] device slot #: a new reason a pipeline was not made: pixel shader: not written: MIMG #, a sampler the pass cannot tell
    variant x1: [d#d#_xs] device slot #: a new reason a pipeline was not made: pixel shader: not written: a resource taken from the descriptor heap by number
    variant x3: [d#d#_xs] device slot #: a new reason a pipeline was not made: pixel shader: not written: MIMG #, a fixed sampler (how the program receives one is not read yet)
  boot1 first at line 447: [d3d12_xs] device slot 86: a new reason a pipeline was not made: vertex shader: s9 holds an address the PC gives as a binding and is read as a number (by SOP2 16)
    variant x1: [d#d#_xs] device slot #: a new reason a pipeline was not made: vertex shader: s# holds an address the PC gives as a binding and is read as a number (by SOP# #)
    variant x1: device slot #: a new reason a pipeline was not made: pixel shader: not written: a texel read whose values go to an instruction the pass cannot type
    variant x1: [d#d#_xs] device slot #: a new reason a pipeline was not made: pixel shader: not written: MIMG #, a sampler the pass cannot tell
    variant x1: [d#d#_xs] device slot #: a new reason a pipeline was not made: pixel shader: not written: a resource taken from the descriptor heap by number
    variant x2: [d#d#_xs] device slot #: a new reason a pipeline was not made: pixel shader: not written: MIMG #, a fixed sampler (how the program receives one is not read yet)
    variant x3: [d#d#_xs] device slot #: a new reason a pipeline was not made: pixel shader: not written: SOP# #
  boot2 first at line 520: [d3d12_xs] device slot 86: a new reason a pipeline was not made: vertex shader: s9 holds an address the PC gives as a binding and is read as a number (by SOP2 16)
    variant x1: [d#d#_xs] device slot #: a new reason a pipeline was not made: vertex shader: s# holds an address the PC gives as a binding and is read as a number (by SOP# #)
    variant x1: [d#d#_xs] device slot #: a new reason a pipeline was not made: pixel shader: not written: a texel read whose values go to an instruction the pass cannot type
    variant x1: [d#d#_xs] device slot #: a new reason a pipeline was not made: pixel shader: not written: MIMG #, a sampler the pass cannot tell
    variant x1: [d#d#_xs] device slot #: a new reason a pipeline was not made: pixel shader: not written: a resource taken from the descriptor heap by number
    variant x3: [d#d#_xs] device slot #: a new reason a pipeline was not made: pixel shader: not written: MIMG #, a fixed sampler (how the program receives one is not read yet)
    variant x3: [d#d#_xs] device slot #: a new reason a pipeline was not made: pixel shader: not written: SOP# #

## K1  [PC D3D12 layer]  shared fences not supported - a regular fence; fence flags ignored
counts: port 10 / boot1 10 / boot2 10
  port first at line 85: 22f4:fixme:d3d12_device_CreateFence: Shared fences not supported by Vulkan host, returning regular fence.
    variant x5: #f#:fixme:d#d#_device_CreateFence: Shared fences not supported by Vulkan host, returning regular fence.
    variant x5: #f#:fixme:d#d#_fence_init: Ignoring flags #.
  boot1 first at line 240: 2390:fixme:d3d12_device_CreateFence: Shared fences not supported by Vulkan host, returning regular fence.
    variant x5: #:fixme:d#d#_device_CreateFence: Shared fences not supported by Vulkan host, returning regular fence.
    variant x5: #:fixme:d#d#_fence_init: Ignoring flags #.
  boot2 first at line 260: 6910:fixme:d3d12_device_CreateFence: Shared fences not supported by Vulkan host, returning regular fence.
    variant x5: #:fixme:d#d#_device_CreateFence: Shared fences not supported by Vulkan host, returning regular fence.
    variant x5: #:fixme:d#d#_fence_init: Ignoring flags #.

## K2  [PC D3D12 layer]  descriptor handle size of an unknown heap type
counts: port 1 / boot1 1 / boot2 1
  port first at line 127: 22f4:fixme:d3d12_device_get_descriptor_handle_increment_size: Unhandled type 0x4.
  boot1 first at line 281: 2390:fixme:d3d12_device_get_descriptor_handle_increment_size: Unhandled type 0x4.
  boot2 first at line 303: 6910:fixme:d3d12_device_get_descriptor_handle_increment_size: Unhandled type 0x4.

## K3  [PC D3D12 layer]  root signature flags ignored
counts: port 17 / boot1 17 / boot2 17
  port first at line 153: 22f4:fixme:d3d12_root_signature_init_global: Ignoring root signature flags 0x3000000.
  boot1 first at line 307: 2390:fixme:d3d12_root_signature_init_global: Ignoring root signature flags 0x3000000.
  boot2 first at line 329: 6910:fixme:d3d12_root_signature_init_global: Ignoring root signature flags 0x3000000.

## K4  [PC D3D12 layer]  a buffer larger than the PC's largest buffer
counts: port 1 / boot1 1 / boot2 1
  port first at line 290: 22f4:fixme:vkd3d_create_buffer: Buffer size 6538919936 exceeds maxBufferSize of 2147483648.
  boot1 first at line 445: 2390:fixme:vkd3d_create_buffer: Buffer size 6538919936 exceeds maxBufferSize of 2147483648.
  boot2 first at line 516: 6910:fixme:vkd3d_create_buffer: Buffer size 6538919936 exceeds maxBufferSize of 2147483648.

## Kxx  [PC D3D12 layer]  any other err/fixme/warn of the PC D3D12 layer
counts: port 0 / boot1 0 / boot2 0

## WIN  [window]  the program's window made as on the console: no frame
counts: port 1 / boot1 1 / boot2 1
  port first at line 48: [window] the program's window (asked: style 0xcf0000, 3840 x 2160) made as on the console: no frame (style 0x80000000), over the main screen \\.\DISPLAY1 at 0,0, 3840 x 2160 -> made
  boot1 first at line 194: [window] the program's window (asked: style 0xcf0000, 3840 x 2160) made as on the console: no frame (style 0x80000000), over the main screen \\.\DISPLAY1 at 0,0, 3840 x 2160 -> made
  boot2 first at line 201: [window] the program's window (asked: style 0xcf0000, 3840 x 2160) made as on the console: no frame (style 0x80000000), over the main screen \\.\DISPLAY1 at 0,0, 3840 x 2160 -> made

## FAULT  [fault]  the access fault that ends the run
counts: port 1 / boot1 0 / boot2 0
  port first at line 1119: [fault] exception 0xc0000005 (read at 0xffffffffffffffff) at 0x7ff61ef860a3, instruction 0x7ff61ef860a3, rcx 0x29409338440 rdx 0xc265afed00 rsp 0xc265afebd0 [rsp] 0x400000002 (instruction image+0x13360a3) [rcx] 0x29409338440 bytes: 00 00 80 3f 00 00 80 3f 00 00 80 3f 00 00 00 00 00 00 80 3f 00 00 80 3f 00 00 80 3f 00 00 00 00

## Pipeline reasons (each one an item P..), from 'a new reason' lines and the per-pipeline lines
### P01  a shader of stage # (the pass writes vertex and pixel only)
  'new reason' lines: port 1 / boot1 1 / boot2 1; refused pipeline lines: port 0 / boot1 0 / boot2 0
  port first at line 925
  boot1 first at line 1201
  boot2 first at line 4966
### P02  pixel shader: not written: EXP #, an output of a kind the pass does not carry
  'new reason' lines: port 1 / boot1 0 / boot2 1; refused pipeline lines: port 0 / boot1 0 / boot2 0
  port first at line 1051
  boot2 first at line 9613
### P03  pixel shader: not written: MIMG #
  'new reason' lines: port 1 / boot1 0 / boot2 1; refused pipeline lines: port 0 / boot1 0 / boot2 0
  port first at line 1055
  boot2 first at line 9618
### P04  pixel shader: not written: MIMG #, #-bit address components
  'new reason' lines: port 1 / boot1 1 / boot2 1; refused pipeline lines: port 0 / boot1 0 / boot2 0
  port first at line 1011
  boot1 first at line 1396
  boot2 first at line 5234
### P05  pixel shader: not written: MIMG #, a fixed sampler (how the program receives one is not read yet)
  'new reason' lines: port 3 / boot1 3 / boot2 3; refused pipeline lines: port 0 / boot1 0 / boot2 0
  port first at line 616
  boot1 first at line 777
  boot2 first at line 1600
### P06  pixel shader: not written: MIMG #, a sampler the pass cannot tell
  'new reason' lines: port 1 / boot1 1 / boot2 1; refused pipeline lines: port 0 / boot1 2 / boot2 2
  port first at line 557
  boot1 first at line 739
    boot1 returns: image+0x2479a8d x2
  boot2 first at line 1415
    boot2 returns: image+0x2479a8d x2
### P07  pixel shader: not written: MUBUF #, an element index into a buffer that is not a constant buffer
  'new reason' lines: port 1 / boot1 1 / boot2 1; refused pipeline lines: port 0 / boot1 0 / boot2 0
  port first at line 983
  boot1 first at line 1381
  boot2 first at line 5108
### P08  pixel shader: not written: SOP# #
  'new reason' lines: port 3 / boot1 3 / boot2 3; refused pipeline lines: port 0 / boot1 1 / boot2 1
  port first at line 768
  boot1 first at line 960
    boot1 returns: image+0x2479a8d x1
  boot2 first at line 4696
    boot2 returns: image+0x2479a8d x1
### P09  pixel shader: not written: SOPK #
  'new reason' lines: port 1 / boot1 0 / boot2 1; refused pipeline lines: port 0 / boot1 0 / boot2 0
  port first at line 1052
  boot2 first at line 9614
### P10  pixel shader: not written: VOP# #
  'new reason' lines: port 7 / boot1 7 / boot2 7; refused pipeline lines: port 0 / boot1 0 / boot2 0
  port first at line 935
  boot1 first at line 1216
  boot2 first at line 4991
### P11  pixel shader: not written: VOP# # v_madak_f#
  'new reason' lines: port 1 / boot1 1 / boot2 1; refused pipeline lines: port 0 / boot1 0 / boot2 0
  port first at line 927
  boot1 first at line 1203
  boot2 first at line 4970
### P12  pixel shader: not written: VOP# #, a modifier on a select
  'new reason' lines: port 1 / boot1 1 / boot2 1; refused pipeline lines: port 0 / boot1 0 / boot2 0
  port first at line 1029
  boot1 first at line 1413
  boot2 first at line 5588
### P13  pixel shader: not written: a constant buffer read at a place computed at run time
  'new reason' lines: port 1 / boot1 1 / boot2 1; refused pipeline lines: port 0 / boot1 0 / boot2 0
  port first at line 961
  boot1 first at line 1258
  boot2 first at line 5041
### P14  pixel shader: not written: a resource taken from the descriptor heap by number
  'new reason' lines: port 1 / boot1 1 / boot2 1; refused pipeline lines: port 0 / boot1 0 / boot2 0
  port first at line 562
  boot1 first at line 745
  boot2 first at line 1431
### P15  pixel shader: not written: a texel read whose values go to an instruction the pass cannot type
  'new reason' lines: port 1 / boot1 1 / boot2 1; refused pipeline lines: port 1 / boot1 5 / boot2 5
  port first at line 535
    port returns: image+0x2479a8d x1
  boot1 first at line 701
    boot1 returns: image+0x2479a8d x5
  boot2 first at line 1272
    boot2 returns: image+0x2479a8d x5
### P16  pixel shader: not written: a texel read whose values the program takes as whole numbers
  'new reason' lines: port 1 / boot1 1 / boot2 1; refused pipeline lines: port 0 / boot1 0 / boot2 0
  port first at line 1010
  boot1 first at line 1395
  boot2 first at line 5195
### P17  pixel shader: not written: a texel read, and no use of its values tells the kind of number
  'new reason' lines: port 1 / boot1 1 / boot2 1; refused pipeline lines: port 0 / boot1 0 / boot2 0
  port first at line 1019
  boot1 first at line 1403
  boot2 first at line 5260
### P18  pixel shader: reads v# before any write, and nothing is known to provide it
  'new reason' lines: port 1 / boot1 1 / boot2 1; refused pipeline lines: port 0 / boot1 0 / boot2 0
  port first at line 931
  boot1 first at line 1208
  boot2 first at line 4975
### P19  pixel shader: s# holds a word of a descriptor and is read as a number
  'new reason' lines: port 1 / boot1 1 / boot2 1; refused pipeline lines: port 0 / boot1 0 / boot2 0
  port first at line 933
  boot1 first at line 1210
  boot2 first at line 4977
### P20  pixel shader: the decode: the program ends at word # but there are # word(s) after it
  'new reason' lines: port 21 / boot1 14 / boot2 21; refused pipeline lines: port 0 / boot1 1 / boot2 1
  port first at line 929
  boot1 first at line 1205
    boot1 returns: image+0x2479a8d x1
  boot2 first at line 4972
    boot2 returns: image+0x2479a8d x1
### P21  the stream's root signature was not created by the program's own code
  'new reason' lines: port 1 / boot1 0 / boot2 1; refused pipeline lines: port 13 / boot1 0 / boot2 0
  port first at line 532
    port returns: image+0x2479a8d x13
  boot2 first at line 9621
### P22  vertex shader: not written: MIMG #, #-bit address components
  'new reason' lines: port 1 / boot1 1 / boot2 1; refused pipeline lines: port 0 / boot1 0 / boot2 0
  port first at line 1001
  boot1 first at line 1386
  boot2 first at line 5177
### P23  vertex shader: not written: MUBUF #
  'new reason' lines: port 1 / boot1 1 / boot2 1; refused pipeline lines: port 0 / boot1 1 / boot2 1
  port first at line 1015
  boot1 first at line 1399
    boot1 returns: image+0x2479a8d x1
  boot2 first at line 5247
    boot2 returns: image+0x2479a8d x1
### P24  vertex shader: not written: MUBUF #, an element index into a buffer that is not a constant buffer
  'new reason' lines: port 2 / boot1 2 / boot2 2; refused pipeline lines: port 0 / boot1 0 / boot2 0
  port first at line 928
  boot1 first at line 1204
  boot2 first at line 4971
### P25  vertex shader: not written: SOP# #
  'new reason' lines: port 2 / boot1 2 / boot2 2; refused pipeline lines: port 0 / boot1 0 / boot2 0
  port first at line 1022
  boot1 first at line 1406
  boot2 first at line 5290
### P26  vertex shader: not written: SOPK #
  'new reason' lines: port 1 / boot1 1 / boot2 1; refused pipeline lines: port 0 / boot1 0 / boot2 0
  port first at line 926
  boot1 first at line 1202
  boot2 first at line 4968
### P27  vertex shader: not written: VOP# #
  'new reason' lines: port 2 / boot1 2 / boot2 2; refused pipeline lines: port 0 / boot1 0 / boot2 0
  port first at line 1030
  boot1 first at line 1414
  boot2 first at line 5589
### P28  vertex shader: reads s# before any write, and nothing is known to provide it
  'new reason' lines: port 1 / boot1 1 / boot2 1; refused pipeline lines: port 0 / boot1 0 / boot2 0
  port first at line 1038
  boot1 first at line 1421
  boot2 first at line 6340
### P29  vertex shader: reads v# before any write, and nothing is known to provide it
  'new reason' lines: port 1 / boot1 1 / boot2 1; refused pipeline lines: port 0 / boot1 0 / boot2 0
  port first at line 962
  boot1 first at line 1259
  boot2 first at line 5042
### P30  vertex shader: s# holds an address the PC gives as a binding and is read as a number (by SOP# #)
  'new reason' lines: port 1 / boot1 1 / boot2 1; refused pipeline lines: port 6 / boot1 6 / boot2 6
  port first at line 292
    port returns: image+0x2479a8d x6
  boot1 first at line 447
    boot1 returns: image+0x2479a8d x6
  boot2 first at line 520
    boot2 returns: image+0x2479a8d x6
### P31  vertex shader: the decode: the program ends at word # but there are # word(s) after it
  'new reason' lines: port 1 / boot1 1 / boot2 1; refused pipeline lines: port 0 / boot1 0 / boot2 0
  port first at line 963
  boot1 first at line 1260
  boot2 first at line 5046

## Lines that look like a no but belong to no item (to check by hand)
- boot2 82 (line 7027): [boot]   movie 1: first word 0x0, definition NOT there, placed under "", depends on number 0x3fffff
- port 12 (line 305) / boot1 12 (line 461) / boot2 12 (line 537): [xg_xs] copied subresource 0 (32768 bytes) from 0000029313AD7390 into texture memory 0000029358602000 + 0x0 [texture 256 x 128, format code 61]
- boot2 26 (line 335): [pipeline flow]   slot 62: 1 asked, 1 different requests, 0 repeats (the most asked one 1 times), 1 made; answering took 0.00 s together, the longest 0.4 ms; root signatures: 1 with a made pipeline, 0 with a refused one, 0 in both
- boot2 21 (line 9690): [d3d12_xs] [ray census]   not made: pixel shader: the decode: the program ends at word 102 but there are 4 word(s) after it: 0 with the ray test, 1 without, 0 not read; different shaders: 0 with the ray test, 2 without
- boot2 12 (line 1397): [d3d12_xs] [ray census]   not made: vertex shader: s9 holds an address the PC gives as a binding and is read as a number (by SOP2 16): 0 with the ray test, 6 without, 0 not read; different shaders: 0 with the ray test, 2 without
- port 1 (line 536) / boot1 5 (line 715) / boot2 5 (line 1277): [d3d12_xs] device slot 86 #18: 688 bytes, subobject types 0 1 2, 1 shader(s) written -> 0x80070057: pixel shader: not written: a texel read whose values go to an instruction the pass cannot type; 0 made, 16 not so far (returns to 
- boot2 10 (line 1396): [d3d12_xs] [ray census]   not made: pixel shader: not written: a texel read whose values go to an instruction the pass cannot type: 0 with the ray test, 24 without, 0 not read; different shaders: 0 with the ray test, 6 without
- boot2 9 (line 1426): [d3d12_xs] [ray census]   not made: pixel shader: not written: MIMG 32, a sampler the pass cannot tell: 0 with the ray test, 12 without, 0 not read; different shaders: 0 with the ray test, 3 without
- boot2 8 (line 1453): [d3d12_xs] [ray census]   not made: pixel shader: not written: a resource taken from the descriptor heap by number: 0 with the ray test, 18 without, 0 not read; different shaders: 0 with the ray test, 6 without
- boot2 7 (line 9674): [d3d12_xs] [ray census]   not made: pixel shader: not written: VOP1 43: 0 with the ray test, 6 without, 0 not read; different shaders: 0 with the ray test, 7 without
- boot2 5 (line 6372): [boot]     d135 text +0x120: "rockstar.blip.BlipPaymentAppDefault02"
- port 4 (line 1129): [fault]   r8 0xe0
- boot1 2 (line 740) / boot2 2 (line 1416): [d3d12_xs] device slot 86 #2011: 688 bytes, subobject types 0 1 2, 1 shader(s) written -> 0x80070057: pixel shader: not written: MIMG 32, a sampler the pass cannot tell; 1979 made, 32 not so far (returns to 0000000142479A8D)
- port 1 (line 13) / boot1 1 (line 90) / boot2 1 (line 90): [d3d12_xs] [shader store] loaded 8509 written shaders (4205 of them refusals, kept with their reason) from C:\Users\<user>\AppData\Local\whiwhi\shader-store\translator-5680e1dfa3f29101-1.bin in 0.02 s, before the program starts
- port 1 (line 51) / boot1 1 (line 197) / boot2 1 (line 204): [d3d12_xs] vkd3d's configuration: no_default_heap_robustness (the slots of a heap start at its memory)
- boot2 3 (line 9664): [d3d12_xs] [ray census]   not made: pixel shader: not written: MIMG 32, a fixed sampler (how the program receives one is not read yet): 0 with the ray test, 351 without, 0 not read; different shaders: 0 with the ray test, 71 witho
- boot2 3 (line 9670): [d3d12_xs] [ray census]   not made: pixel shader: not written: SOP1 11: 0 with the ray test, 135 without, 0 not read; different shaders: 0 with the ray test, 62 without
- boot2 3 (line 9727): [d3d12_xs] [ray census]   not made: vertex shader: the decode: the program ends at word 2271 but there are 35 word(s) after it: 0 with the ray test, 1 without, 0 not read; different shaders: 0 with the ray test, 2 without
- port 2 (line 1131): [fault]   r10 0x7ff91f3a0000 -> words 0x300905a4d 0xffff00000004 0xb8 0x40 VCRUNTIME140.dll+0x0
- port 2 (line 1135): [fault]   r14 0x294091f1940 -> words 0x7ff624281b10 0x29400000001 0x0 0x0 0x294091f1940
- boot1 1 (line 202) / boot2 1 (line 209): 2390:info:vkd3d_config_flags_init_once: VKD3D_CONFIG='no_default_heap_robustness'.
- boot1 1 (line 227) / boot2 1 (line 246): 2390:fixme:d3d12_device_caps_init_feature_options1: TotalLaneCount = 4096, may be inaccurate.
- boot2 2 (line 9714): [d3d12_xs] [ray census]   not made: vertex shader: not written: MUBUF 12, an element index into a buffer that is not a constant buffer: 0 with the ray test, 10 without, 0 not read; different shaders: 0 with the ray test, 15 withou
- boot2 2 (line 9716): [d3d12_xs] [ray census]   not made: vertex shader: not written: SOP1 15: 0 with the ray test, 2 without, 0 not read; different shaders: 0 with the ray test, 3 without
- boot2 2 (line 9719): [d3d12_xs] [ray census]   not made: vertex shader: not written: VOP1 53: 0 with the ray test, 1 without, 0 not read; different shaders: 0 with the ray test, 2 without
- port 1 (line 2): [fault] the fault report is attached; this process's own program: C:\whiwhi-alpha\game\game_scarlett_master.exe
- port 1 (line 56): 22f4:info:vkd3d_config_flags_init_once: VKD3D_CONFIG='no_default_heap_robustness'.
- port 1 (line 73): 22f4:fixme:d3d12_device_caps_init_feature_options1: TotalLaneCount = 4096, may be inaccurate.
- port 1 (line 1118): [fault] at 14.708 s of the process, on thread 8948:
- port 1 (line 1120): [fault]   [rsp] lies in: 0x400000002
- port 1 (line 1121): [fault]   stack words pointing into code (candidates): [rsp+0x40] image+0x156099a [rsp+0xc8] d3d12_xs.dll+0x88344 [rsp+0xd0] d3d12_xs.dll+0x3fc370 [rsp+0x1e8] image+0x186424
- port 1 (line 1122): [fault]   rax 0x3f8000003f800000
- port 1 (line 1123): [fault]   rbx 0x2940867f0a8 -> words 0x22f400000001 0x7f 0x1 0x3e800000000 0x2940867f0a8
- port 1 (line 1124): [fault]   rcx 0x29409338440 -> words 0x3f8000003f800000 0x3f800000 0x3f8000003f800000 0x3f800000 0x29409338440
- port 1 (line 1125): [fault]   rdx 0xc265afed00 -> words 0x10000a 0x7ff600010100 0xc265afed20 0x0 0xc265afed00
- port 1 (line 1126): [fault]   rsi 0x29409338440 -> words 0x3f8000003f800000 0x3f800000 0x3f8000003f800000 0x3f800000 0x29409338440
- port 1 (line 1127): [fault]   rdi 0x29408680f40 -> words 0x7ff6241ddb60 0x3 0x7ff6241ddc50 0x7ff6241ddc68 0x29408680f40
- port 1 (line 1128): [fault]   rbp 0x0
- port 1 (line 1137): [fault] unwind: +0x186424 +0x18573b +0x184f42 +0x1847d8 +0x1837a2 +0x182eb4 +0x182bba +0x182ab2 +0x183aaf +0x18435f +0x183aaf +0x18435f
- boot1 1 (line 1266): [boot] exception 0xc0000005 (read at 0x8) at 0x14161b994, instruction 0x14161b994, rcx 0x1ec1115a300 rdx 0x7bbdcff018 rsp 0x7bbdcfeb40 [rsp] 0x10 (instruction image+0x161b994) [rcx] 0x1ec1115a300 bytes: f0 e3 37 bb 5a 4b a5 8e 06 
- boot2 1 (line 1993): [decoder] 12.8 s of the process, so far: the decoder called the image's file functions 0 / 0 / 0 / 0 times (in the order handed over) and its memory functions 4 / 0 times; the decoder itself opened 0 file(s) through Windows (0 ref
- boot2 1 (line 5057): [d3d12_xs] [boot] exception 0xc0000005 (read at 0x8) at 0x14161b994, instruction 0x14161b994, rcx 0x1c7cfd31700 rdx 0x7ff8fff438 rsp 0x7ff8ffef60 [rsp] 0x10 (instruction image+0x161b994) [rcx] 0x1c7cfd31700 bytes: d4 f9 da 0e d4 f
- boot2 1 (line 5089): [boot]   memory 0 at 0x1c7cfd31750 (rbx at the fault): 0xffffffffffffffff 0xffffffffffffffff 0x0 0x0 0x0 0x0 0x100000001 0x3f00000000000001 0x0 0x100000000
- boot2 1 (line 5090): [boot]   memory 1 at 0x1c7cfd31700 (rcx at the fault): 0xedaf9d40edaf9d4 0x1 0x3f80000000000000 0xffffffff 0x0 0x3f80000000000000 0xffffffff3f800000 0x0 image+0x61b1ce0 0x98096226
- boot2 1 (line 5091): [boot]   object 2 at 0x1c7cfd31740 (rsi at the fault): image+0x61b1ce0 0x98096226 0xffffffffffffffff 0xffffffffffffffff 0x0 0x0 0x0 0x0 0x100000001 0x3f00000000000001 0x0 0x100000000 0x3f800000 0x0 0x41200000 0x0 0xedaf9d40edaf9d4
- boot2 1 (line 5093): [boot]   object 4 at 0x1c7cfd30140 (r12 at the fault): image+0x61b1ce0 0x1 0xffffffffffffffff 0xffffffffffffffff 0x0 0x1 0x1c7bdb9d320 0x0 0x0 0x0 0x0 0x0 0x0 0x0 0x0 0x0 image+0x61b1ce0 0x1 0xffffffffffffffff 0xffffffffffffffff 0
- boot2 1 (line 5372): [boot]   (400 places looked at on the way to the fault; read only)
- boot2 1 (line 6375): [boot]     d135 text +0x1af: "[rockstar.blip.BlipPaymentAppDefault03"
- boot2 1 (line 9661): [d3d12_xs] [ray census]   not made: a shader of stage 24 (the pass writes vertex and pixel only): 0 with the ray test, 2417 without, 453 not read; different shaders: 0 with the ray test, 1406 without
- boot2 1 (line 9662): [d3d12_xs] [ray census]   not made: pixel shader: not written: EXP 0, an output of a kind the pass does not carry: 0 with the ray test, 2 without, 0 not read; different shaders: 0 with the ray test, 4 without
- boot2 1 (line 9663): [d3d12_xs] [ray census]   not made: pixel shader: not written: MIMG 0, 16-bit address components: 0 with the ray test, 1 without, 0 not read; different shaders: 0 with the ray test, 2 without
- boot2 1 (line 9668): [d3d12_xs] [ray census]   not made: pixel shader: not written: MIMG 8: 0 with the ray test, 6 without, 0 not read; different shaders: 0 with the ray test, 11 without
- boot2 1 (line 9669): [d3d12_xs] [ray census]   not made: pixel shader: not written: MUBUF 12, an element index into a buffer that is not a constant buffer: 0 with the ray test, 30 without, 0 not read; different shaders: 0 with the ray test, 30 without
- boot2 1 (line 9673): [d3d12_xs] [ray census]   not made: pixel shader: not written: SOPK 21: 0 with the ray test, 247 without, 0 not read; different shaders: 0 with the ray test, 107 without
- boot2 1 (line 9677): [d3d12_xs] [ray census]   not made: pixel shader: not written: VOP2 33 v_madak_f32: 0 with the ray test, 14 without, 0 not read; different shaders: 0 with the ray test, 3 without
- boot2 1 (line 9678): [d3d12_xs] [ray census]   not made: pixel shader: not written: VOP3 257, a modifier on a select: 0 with the ray test, 3 without, 0 not read; different shaders: 0 with the ray test, 6 without
- boot2 1 (line 9683): [d3d12_xs] [ray census]   not made: pixel shader: not written: a constant buffer read at a place computed at run time: 0 with the ray test, 3 without, 0 not read; different shaders: 0 with the ray test, 4 without
- boot2 1 (line 9686): [d3d12_xs] [ray census]   not made: pixel shader: not written: a texel read whose values the program takes as whole numbers: 0 with the ray test, 32 without, 0 not read; different shaders: 0 with the ray test, 36 without
- boot2 1 (line 9687): [d3d12_xs] [ray census]   not made: pixel shader: not written: a texel read, and no use of its values tells the kind of number: 0 with the ray test, 1 without, 0 not read; different shaders: 0 with the ray test, 2 without
- boot2 1 (line 9688): [d3d12_xs] [ray census]   not made: pixel shader: reads v2 before any write, and nothing is known to provide it: 0 with the ray test, 9 without, 0 not read; different shaders: 0 with the ray test, 2 without
- boot2 1 (line 9689): [d3d12_xs] [ray census]   not made: pixel shader: s5 holds a word of a descriptor and is read as a number: 0 with the ray test, 2 without, 0 not read; different shaders: 0 with the ray test, 2 without
- boot2 1 (line 9711): [d3d12_xs] [ray census]   not made: the stream's root signature was not created by the program's own code: 0 with the ray test, 5 without, 0 not read; different shaders: 0 with the ray test, 4 without
- boot2 1 (line 9712): [d3d12_xs] [ray census]   not made: vertex shader: not written: MIMG 0, 16-bit address components: 0 with the ray test, 27 without, 0 not read; different shaders: 0 with the ray test, 36 without
- boot2 1 (line 9713): [d3d12_xs] [ray census]   not made: vertex shader: not written: MUBUF 0: 0 with the ray test, 1451 without, 0 not read; different shaders: 0 with the ray test, 160 without
- boot2 1 (line 9718): [d3d12_xs] [ray census]   not made: vertex shader: not written: SOPK 21: 0 with the ray test, 26 without, 0 not read; different shaders: 0 with the ray test, 18 without
- boot2 1 (line 9721): [d3d12_xs] [ray census]   not made: vertex shader: not written: VOP3 257, a modifier on a select: 0 with the ray test, 3 without, 0 not read; different shaders: 0 with the ray test, 1 without
- boot2 1 (line 9722): [d3d12_xs] [ray census]   not made: vertex shader: reads s0 before any write, and nothing is known to provide it: 0 with the ray test, 10 without, 0 not read; different shaders: 0 with the ray test, 10 without
- boot2 1 (line 9723): [d3d12_xs] [ray census]   not made: vertex shader: reads v3 before any write, and nothing is known to provide it: 0 with the ray test, 145 without, 0 not read; different shaders: 0 with the ray test, 214 without
