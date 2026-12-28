#include "bf3/patch/release.hpp"

namespace bf3::patch {
namespace {
const ScalarEdit edits_0[] = {
    {10712, -1978208716, -1963501257, "EventConnections[6].SourceEvent.Id",
     "6ee3630b-a3e9-ab6f-e8cb-019f90fdcc92"},
    {10732, -1963501257, -1978208716, "EventConnections[7].SourceEvent.Id",
     "6ee3630b-a3e9-ab6f-e8cb-019f90fdcc92"},
};
const ScalarEdit edits_1[] = {
    {27836, -2147483647, -2147483648, "InputConfiguration[Win32]",
     "8a96c2be-f415-465a-720b-da29d895dc69"},
};
const ScalarEdit edits_2[] = {
    {16760, 1, 2, "Actions array reference", "dfc1cbaa-06b6-44b8-86bc-026291aeb4b3"},
};
const ScalarEdit edits_3[] = {
    {17160, 1, 2, "Actions array reference", "f760c1e9-ed82-4534-8f8d-bf744864c502"},
};
const ScalarEdit edits_4[] = {
    {17432, 1, 2, "Actions array reference", "ffd153b2-0310-4340-9670-82f6fcc56427"},
};
const ScalarEdit edits_5[] = {
    {16520, 1, 2, "Actions array reference", "777ee5f7-413a-4a3c-b3b4-331f387acbbc"},
};
const ScalarEdit edits_6[] = {
    {17960, 1, 2, "Actions array reference", "80ae2f16-e7e8-439f-a3fa-1f930aac13b9"},
};
const ScalarEdit edits_7[] = {
    {17320, 1, 2, "Actions array reference", "1fcfdc2b-3135-42b7-a839-546cdf79e32c"},
};
const ScalarEdit edits_8[] = {
    {27852, -2147483647, -2147483648, "InputConfiguration[Win32]",
     "b38ab940-e0e8-eafd-e963-75ad9bb00e9d"},
};
const ScalarEdit edits_9[] = {
    {10464, -1978208716, -1963501257, "EventConnections[10].SourceEvent.Id",
     "6bbe3275-1dc2-43ab-b7b2-f0391f424c28"},
    {10484, -1963501257, -1978208716, "EventConnections[11].SourceEvent.Id",
     "6bbe3275-1dc2-43ab-b7b2-f0391f424c28"},
};
const ScalarEdit edits_10[] = {
    {27852, -2147483647, -2147483648, "InputConfiguration[Win32]",
     "f281f3c4-2c9a-e28e-9425-348ba736df4a"},
};
const ScalarEdit edits_11[] = {
    {37836, -1978208716, -1963501257, "EventConnections[44].SourceEvent.Id",
     "e424b5f0-a9ef-4e42-a4dc-8a309591faa3"},
    {37856, -1978208716, -1963501257, "EventConnections[45].SourceEvent.Id",
     "e424b5f0-a9ef-4e42-a4dc-8a309591faa3"},
    {37896, -1963501257, -1978208716, "EventConnections[47].SourceEvent.Id",
     "e424b5f0-a9ef-4e42-a4dc-8a309591faa3"},
    {37916, -1963501257, -1978208716, "EventConnections[48].SourceEvent.Id",
     "e424b5f0-a9ef-4e42-a4dc-8a309591faa3"},
};
const ScalarEdit edits_12[] = {
    {9240, -1978208716, -1963501257, "EventConnections[10].SourceEvent.Id",
     "ef3e4dad-285d-4c94-829d-1a22f2a60581"},
    {9260, -1963501257, -1978208716, "EventConnections[11].SourceEvent.Id",
     "ef3e4dad-285d-4c94-829d-1a22f2a60581"},
};
const ScalarEdit edits_13[] = {
    {28248, -1978208716, -1963501257, "EventConnections[262].SourceEvent.Id",
     "f7d0f3bb-422f-4923-a399-be12ef0722ba"},
    {28268, -1978208716, -1963501257, "EventConnections[263].SourceEvent.Id",
     "f7d0f3bb-422f-4923-a399-be12ef0722ba"},
    {28308, -1963501257, -1978208716, "EventConnections[265].SourceEvent.Id",
     "f7d0f3bb-422f-4923-a399-be12ef0722ba"},
    {28328, -1963501257, -1978208716, "EventConnections[266].SourceEvent.Id",
     "f7d0f3bb-422f-4923-a399-be12ef0722ba"},
};
const ScalarEdit edits_14[] = {
    {27868, -2147483647, -2147483648, "InputConfiguration[Win32]",
     "e92576e9-eb26-3ca8-91fa-739acae84719"},
};
const ScalarEdit edits_15[] = {
    {23920, -1963501257, -1978208716, "EventConnections[53].SourceEvent.Id",
     "59c4eaa3-5efa-47e4-94d0-f825a744671a"},
    {23960, -1978208716, -1963501257, "EventConnections[55].SourceEvent.Id",
     "59c4eaa3-5efa-47e4-94d0-f825a744671a"},
};
const ScalarEdit edits_16[] = {
    {78200, -1978208716, -1963501257, "EventConnections[217].SourceEvent.Id",
     "2715a106-6de5-48a5-86c6-f79a264d3320"},
    {78220, -1963501257, -1978208716, "EventConnections[218].SourceEvent.Id",
     "2715a106-6de5-48a5-86c6-f79a264d3320"},
    {78380, -1978208716, -1963501257, "EventConnections[226].SourceEvent.Id",
     "2715a106-6de5-48a5-86c6-f79a264d3320"},
    {78400, -1963501257, -1978208716, "EventConnections[227].SourceEvent.Id",
     "2715a106-6de5-48a5-86c6-f79a264d3320"},
};
const ScalarEdit edits_17[] = {
    {27868, -2147483647, -2147483648, "InputConfiguration[Win32]",
     "bc141aa0-504f-3839-69fc-7d1871b55774"},
};
const ScalarEdit edits_18[] = {
    {27852, -2147483647, -2147483648, "InputConfiguration[Win32]",
     "d7f827cc-1107-6f93-37b0-07a1759249da"},
};
const ScalarEdit edits_19[] = {
    {68340, -1978208716, -1963501257, "EventConnections[542].SourceEvent.Id",
     "9b88adc4-cb59-409c-b13b-8b0d4e759520"},
    {68360, -1963501257, -1978208716, "EventConnections[543].SourceEvent.Id",
     "9b88adc4-cb59-409c-b13b-8b0d4e759520"},
};
const ScalarEdit edits_20[] = {
    {43200, -1978208716, -1963501257, "EventConnections[66].SourceEvent.Id",
     "fc80effe-8528-43e8-9a4a-39598e25c16d"},
    {43220, -1978208716, -1963501257, "EventConnections[67].SourceEvent.Id",
     "fc80effe-8528-43e8-9a4a-39598e25c16d"},
    {43280, -1963501257, -1978208716, "EventConnections[70].SourceEvent.Id",
     "fc80effe-8528-43e8-9a4a-39598e25c16d"},
    {43300, -1963501257, -1978208716, "EventConnections[71].SourceEvent.Id",
     "fc80effe-8528-43e8-9a4a-39598e25c16d"},
    {43320, -1978208716, -1963501257, "EventConnections[72].SourceEvent.Id",
     "fc80effe-8528-43e8-9a4a-39598e25c16d"},
    {43340, -1978208716, -1963501257, "EventConnections[73].SourceEvent.Id",
     "fc80effe-8528-43e8-9a4a-39598e25c16d"},
    {43400, -1963501257, -1978208716, "EventConnections[76].SourceEvent.Id",
     "fc80effe-8528-43e8-9a4a-39598e25c16d"},
    {43420, -1963501257, -1978208716, "EventConnections[77].SourceEvent.Id",
     "fc80effe-8528-43e8-9a4a-39598e25c16d"},
    {43460, -1978208716, -1963501257, "EventConnections[79].SourceEvent.Id",
     "fc80effe-8528-43e8-9a4a-39598e25c16d"},
    {43500, -1963501257, -1978208716, "EventConnections[81].SourceEvent.Id",
     "fc80effe-8528-43e8-9a4a-39598e25c16d"},
    {43540, -1978208716, -1963501257, "EventConnections[83].SourceEvent.Id",
     "fc80effe-8528-43e8-9a4a-39598e25c16d"},
    {43580, -1963501257, -1978208716, "EventConnections[85].SourceEvent.Id",
     "fc80effe-8528-43e8-9a4a-39598e25c16d"},
};
const ScalarEdit edits_21[] = {
    {188048, -1963501257, -1978208716, "EventConnections[900].SourceEvent.Id",
     "42afd486-3409-4b24-89b7-99479c0bc091"},
    {188068, -1978208716, -1963501257, "EventConnections[901].SourceEvent.Id",
     "42afd486-3409-4b24-89b7-99479c0bc091"},
    {188088, -1978208716, -1963501257, "EventConnections[902].SourceEvent.Id",
     "42afd486-3409-4b24-89b7-99479c0bc091"},
    {188108, -1978208716, -1963501257, "EventConnections[903].SourceEvent.Id",
     "42afd486-3409-4b24-89b7-99479c0bc091"},
    {188128, -1978208716, -1963501257, "EventConnections[904].SourceEvent.Id",
     "42afd486-3409-4b24-89b7-99479c0bc091"},
    {188148, -1978208716, -1963501257, "EventConnections[905].SourceEvent.Id",
     "42afd486-3409-4b24-89b7-99479c0bc091"},
};
const ScalarEdit edits_22[] = {
    {68540, -1963501257, -1978208716, "EventConnections[1072].SourceEvent.Id",
     "e7704092-443e-1d6f-e680-8e893185835e"},
    {68640, -1978208716, -1963501257, "EventConnections[1077].SourceEvent.Id",
     "e7704092-443e-1d6f-e680-8e893185835e"},
    {68660, -1963501257, -1978208716, "EventConnections[1078].SourceEvent.Id",
     "e7704092-443e-1d6f-e680-8e893185835e"},
    {68700, -1978208716, -1963501257, "EventConnections[1080].SourceEvent.Id",
     "e7704092-443e-1d6f-e680-8e893185835e"},
    {68740, -1963501257, -1978208716, "EventConnections[1082].SourceEvent.Id",
     "e7704092-443e-1d6f-e680-8e893185835e"},
    {68820, -1978208716, -1963501257, "EventConnections[1086].SourceEvent.Id",
     "e7704092-443e-1d6f-e680-8e893185835e"},
    {68860, -1963501257, -1978208716, "EventConnections[1088].SourceEvent.Id",
     "e7704092-443e-1d6f-e680-8e893185835e"},
    {68880, -1978208716, -1963501257, "EventConnections[1089].SourceEvent.Id",
     "e7704092-443e-1d6f-e680-8e893185835e"},
};
const ScalarEdit edits_23[] = {
    {27852, -2147483647, -2147483648, "InputConfiguration[Win32]",
     "9bc3dc13-f5e4-8e65-ca4d-c47489e46ad5"},
};
const ScalarEdit edits_24[] = {
    {16060, -1978208716, -1963501257, "EventConnections[70].SourceEvent.Id",
     "fbb15f03-bb9d-4af2-a71d-99bd14ea821c"},
};
const ScalarEdit edits_25[] = {
    {27868, -2147483647, -2147483648, "InputConfiguration[Win32]",
     "775831cd-a29b-02a8-9147-544e25776908"},
};
const ScalarEdit edits_26[] = {
    {60988, -1978208716, -1963501257, "EventConnections[344].SourceEvent.Id",
     "bf1d5811-f40b-4da5-a733-0f81da5c1e22"},
    {61008, -1963501257, -1978208716, "EventConnections[345].SourceEvent.Id",
     "bf1d5811-f40b-4da5-a733-0f81da5c1e22"},
    {63788, -1978208716, -1963501257, "EventConnections[484].SourceEvent.Id",
     "bf1d5811-f40b-4da5-a733-0f81da5c1e22"},
    {63808, -1963501257, -1978208716, "EventConnections[485].SourceEvent.Id",
     "bf1d5811-f40b-4da5-a733-0f81da5c1e22"},
};
const ScalarEdit edits_27[] = {
    {27852, -2147483647, -2147483648, "InputConfiguration[Win32]",
     "6e5c0f47-9d85-1e81-2da9-d23bd51dbb33"},
};
const ScalarEdit edits_28[] = {
    {27852, -2147483647, -2147483648, "InputConfiguration[Win32]",
     "e8a20b0b-4902-fd55-d5d4-cda339c44b25"},
};
const ScalarEdit edits_29[] = {
    {27852, -2147483647, -2147483648, "InputConfiguration[Win32]",
     "1ae37462-06d1-8b5f-e3fc-92d098535c8a"},
};
const ScalarEdit edits_30[] = {
    {27852, -2147483647, -2147483648, "InputConfiguration[Win32]",
     "3cefbb7a-8a3d-ebd7-720f-cef9fcd7f994"},
};
const ScalarEdit edits_31[] = {
    {11892, -1978208716, -1963501257, "EventConnections[10].SourceEvent.Id",
     "c28498dd-cab9-5787-141f-1cf2920c9e39"},
    {11912, -1963501257, -1978208716, "EventConnections[11].SourceEvent.Id",
     "c28498dd-cab9-5787-141f-1cf2920c9e39"},
};
const ScalarEdit edits_32[] = {
    {27852, -2147483647, -2147483648, "InputConfiguration[Win32]",
     "781ac25b-b977-f769-dec1-01c571b6fca1"},
};
const ScalarEdit edits_33[] = {
    {27852, -2147483647, -2147483648, "InputConfiguration[Win32]",
     "6dc03b3a-f433-52a3-0c32-c05f80d6de44"},
};
const ScalarEdit edits_34[] = {
    {13724, -1978208716, -1963501257, "EventConnections[56].SourceEvent.Id",
     "c6863885-958a-5752-079f-b182ef473fda"},
    {13744, -1963501257, -1978208716, "EventConnections[57].SourceEvent.Id",
     "c6863885-958a-5752-079f-b182ef473fda"},
    {13804, -1978208716, -1963501257, "EventConnections[60].SourceEvent.Id",
     "c6863885-958a-5752-079f-b182ef473fda"},
    {13824, -1963501257, -1978208716, "EventConnections[61].SourceEvent.Id",
     "c6863885-958a-5752-079f-b182ef473fda"},
    {13884, -1978208716, -1963501257, "EventConnections[64].SourceEvent.Id",
     "c6863885-958a-5752-079f-b182ef473fda"},
    {13904, -1963501257, -1978208716, "EventConnections[65].SourceEvent.Id",
     "c6863885-958a-5752-079f-b182ef473fda"},
    {13964, -1978208716, -1963501257, "EventConnections[68].SourceEvent.Id",
     "c6863885-958a-5752-079f-b182ef473fda"},
    {13984, -1963501257, -1978208716, "EventConnections[69].SourceEvent.Id",
     "c6863885-958a-5752-079f-b182ef473fda"},
    {14164, -1978208716, -1963501257, "EventConnections[78].SourceEvent.Id",
     "c6863885-958a-5752-079f-b182ef473fda"},
    {14184, -1963501257, -1978208716, "EventConnections[79].SourceEvent.Id",
     "c6863885-958a-5752-079f-b182ef473fda"},
    {15364, -1963501257, -1978208716, "EventConnections[138].SourceEvent.Id",
     "c6863885-958a-5752-079f-b182ef473fda"},
    {15404, -1978208716, -1963501257, "EventConnections[140].SourceEvent.Id",
     "c6863885-958a-5752-079f-b182ef473fda"},
    {15644, -1978208716, -1963501257, "EventConnections[152].SourceEvent.Id",
     "c6863885-958a-5752-079f-b182ef473fda"},
    {15664, -1963501257, -1978208716, "EventConnections[153].SourceEvent.Id",
     "c6863885-958a-5752-079f-b182ef473fda"},
};
const ScalarEdit edits_35[] = {
    {14112, -1978208716, -1963501257, "EventConnections[59].SourceEvent.Id",
     "5b947e5b-075d-47f4-963c-4f336dde68b9"},
    {14132, -1963501257, -1978208716, "EventConnections[60].SourceEvent.Id",
     "5b947e5b-075d-47f4-963c-4f336dde68b9"},
    {14192, -1978208716, -1963501257, "EventConnections[63].SourceEvent.Id",
     "5b947e5b-075d-47f4-963c-4f336dde68b9"},
    {14212, -1963501257, -1978208716, "EventConnections[64].SourceEvent.Id",
     "5b947e5b-075d-47f4-963c-4f336dde68b9"},
    {14252, -1978208716, -1963501257, "EventConnections[66].SourceEvent.Id",
     "5b947e5b-075d-47f4-963c-4f336dde68b9"},
    {14272, -1963501257, -1978208716, "EventConnections[67].SourceEvent.Id",
     "5b947e5b-075d-47f4-963c-4f336dde68b9"},
    {14352, -1978208716, -1963501257, "EventConnections[71].SourceEvent.Id",
     "5b947e5b-075d-47f4-963c-4f336dde68b9"},
    {14372, -1963501257, -1978208716, "EventConnections[72].SourceEvent.Id",
     "5b947e5b-075d-47f4-963c-4f336dde68b9"},
    {14432, -1978208716, -1963501257, "EventConnections[75].SourceEvent.Id",
     "5b947e5b-075d-47f4-963c-4f336dde68b9"},
    {14452, -1963501257, -1978208716, "EventConnections[76].SourceEvent.Id",
     "5b947e5b-075d-47f4-963c-4f336dde68b9"},
    {14492, -1978208716, -1963501257, "EventConnections[78].SourceEvent.Id",
     "5b947e5b-075d-47f4-963c-4f336dde68b9"},
    {14512, -1963501257, -1978208716, "EventConnections[79].SourceEvent.Id",
     "5b947e5b-075d-47f4-963c-4f336dde68b9"},
    {14572, -1978208716, -1963501257, "EventConnections[82].SourceEvent.Id",
     "5b947e5b-075d-47f4-963c-4f336dde68b9"},
    {14592, -1963501257, -1978208716, "EventConnections[83].SourceEvent.Id",
     "5b947e5b-075d-47f4-963c-4f336dde68b9"},
    {14672, -1978208716, -1963501257, "EventConnections[87].SourceEvent.Id",
     "5b947e5b-075d-47f4-963c-4f336dde68b9"},
    {14712, -1963501257, -1978208716, "EventConnections[89].SourceEvent.Id",
     "5b947e5b-075d-47f4-963c-4f336dde68b9"},
    {14832, -1978208716, -1963501257, "EventConnections[95].SourceEvent.Id",
     "5b947e5b-075d-47f4-963c-4f336dde68b9"},
    {14872, -1963501257, -1978208716, "EventConnections[97].SourceEvent.Id",
     "5b947e5b-075d-47f4-963c-4f336dde68b9"},
    {16092, -1978208716, -1963501257, "EventConnections[158].SourceEvent.Id",
     "5b947e5b-075d-47f4-963c-4f336dde68b9"},
    {16112, -1963501257, -1978208716, "EventConnections[159].SourceEvent.Id",
     "5b947e5b-075d-47f4-963c-4f336dde68b9"},
};

const ResourceSpec resources[] = {
    {"scenario-routing-00", "characters/shared/animationconfig/animationfreelook", "Data/cas_06.cas", 779062370ULL, 11312, "6e3a5b144a2bf811e416be47865dde02c592e947ee0a5cfe83fdd01ee88db3e1", "b865403ba12804fc2e846b87aad6340bbcde601b1a192343e15a8870e93bb1d4", "bc274102cad30b667b1a04a24dd6eb28a4a01971", "acc90e557678efae451b84ba82195efa3e477353", edits_0, std::size(edits_0)},
    {"console-configuration-01", "default/settings_win32", "Data/cas_01.cas", 958499092ULL, 29152, "69deb46e3a6a31a3f406b415cdc56dbc550331d8ebd9371ba1e978a31f5ce8fe", "7dcb46614d3add7e0a48d8c5a0223101ff716a5d214f582b8393edff30450a46", "8865e4cecc5201437103b10fcf3310426b922945", "3d5c626d25b5f356f9ba1f3f436e029f967299cb", edits_1, std::size(edits_1)},
    {"input-routing-02", "input/venicegunnerinputconcepts", "Data/cas_02.cas", 217841063ULL, 30544, "d53bc07478775b769148c961254855326de64a8b54384d8880b94d50a4dfdef3", "bda3672193a2bff8b4ba6b4440df5fe4e57d55438481036748a2ff778f8a0f11", "02b3cc88beb880911a8f1d7a574353fe9f5f882b", "be19056a12ede1179cbda91e93969b5bd414a14d", edits_2, std::size(edits_2)},
    {"input-routing-03", "input/veniceheliinputconcepts", "Data/cas_03.cas", 76353619ULL, 32176, "347a5884f6d7e2cc2d626f6cc103a7381376f1ecd0dba71b7c12118c3e706bb0", "7a733f2ffc8ebe933f31a2182542852fad5368ac4582d01a799e7b3fd63fda8b", "059d3a81d2415f65209e2f3011211fc54a523d1e", "1471b067afc9d5a70b8b7196bb81426e30fad471", edits_3, std::size(edits_3)},
    {"input-routing-04", "input/venicejetinputconcepts", "Data/cas_05.cas", 200748553ULL, 34864, "b796ff5eb3995d423595d46db2fe48b40ca52666770657a6f5af22de5e29c478", "9ca1646fb55809778862f46133e54293a2315b0d1e79867ccea797779e5c02ef", "5328802e3aa73a4eb54e2ca5d1b44227a88c7dda", "d000e635511c11d2b0d78342fa5ad99a0fcea0ac", edits_4, std::size(edits_4)},
    {"input-routing-05", "input/venicemavinputconcepts", "Data/cas_06.cas", 714523457ULL, 28544, "a02a763fe5f31222e609750693f15ceafdcb78972ea4cb1fed9ee41d8c368838", "4458685ef7c737aebd069b227b702f4d0618767bd66cd1089e3f4dbb3bbb2b80", "60d936bbb59ab510c0e0a837d0521a4406397992", "d0a7d11ae3040370342f7cab1a741013a751f98a", edits_5, std::size(edits_5)},
    {"input-routing-06", "input/venicesoldierinputconcepts", "Data/cas_02.cas", 686901382ULL, 41200, "b633780765e849545dec9229ff2a70e65f47f45a8494701bf195d96c55f0ec61", "8da298ebb3b3fe0a7a4fe165619bbb559e91e19c5a88b81ee3baa200fb59a200", "9812f7269445afc00f9f6cace2750eff8c33c18e", "56acb1bdfe6fa303415cfdbaff1b125cb01240e9", edits_6, std::size(edits_6)},
    {"input-routing-07", "input/venicetankinputconcepts", "Data/cas_06.cas", 314219046ULL, 32816, "5ef539557db16620aadab26796bff558356220fab821ebf82d094c19b2c26a54", "823f4edd3276bbe43d49657b823001b1825b36c636255484c272ada5c555b4fc", "74a4b828d9f326b721f8c196a0ad9bc0f377d26e", "4d110781a486923a2287b2f341f84d918dac1f77", edits_7, std::size(edits_7)},
    {"console-configuration-08", "levels/frontend/frontend/settings_win32", "Data/cas_05.cas", 468410098ULL, 29168, "3ebf914a6b2e099232cf6ca203739a37f9cb1e8bcb517806f672c29e98bba84f", "36ad5c9db861c2a314cffa9f8aec3647373cf2ae9a9e05c3d45176b9c45f3004", "a6e1be9bf778388185cb86e60740c8f46e403ffd", "ca10a5f7ba9ec2bf307217c642583c527fd16c94", edits_8, std::size(edits_8)},
    {"scenario-routing-09", "levels/sp_bank/prefabs/usejavelinlogic", "Data/cas_04.cas", 648194379ULL, 10976, "b5690ab925ce96c875a9e8b5ab8919adccd8d6e723be0eb6353f56a63dd94975", "07166fca63b520de56b523f77379fb14c1831c83b5b7f14ccfba5713ca9502b2", "c203501864d10052f7f1518ff8a633adad492848", "71aaded3945b772e22ecdf93cce1fa77e0889287", edits_9, std::size(edits_9)},
    {"console-configuration-10", "levels/sp_bank/sp_bank/settings_win32", "Data/cas_10.cas", 590689550ULL, 29168, "817dee64806207ba01e1c4d868174f06a1a871ee5205777ac46e6c28e269b1b3", "21a7a24c08c7f77ae1ed442e85e7b993fcbacd978afe39aae3486d51ac850a74", "99c4685d44d48aa318eefd3f73d166d861aa9059", "e9ba2ad005ca220ea5a47538ba7cf2af230ac108", edits_10, std::size(edits_10)},
    {"scenario-routing-11", "levels/sp_earthquake/cellar", "Data/cas_07.cas", 1021083476ULL, 40240, "773ea6139f9b0bc782c0056a5a3c134bf99c992a41aa1398241af7aeb55152ba", "3fd017fd3b9da95214bade3a7ba07d597df87021347f3739a854e1de90939256", "565f7cfef09b0dc13747c68e10af203aafe97696", "c03371b706ab336191868b35d55f6c20f537c625", edits_11, std::size(edits_11)},
    {"scenario-routing-12", "levels/sp_earthquake/prefabs/logic/usesniperlogic", "Data/cas_06.cas", 102794173ULL, 9552, "4c375e78bea1100e45bca959f5d2dc925b7b38153c3406631a47ab955e5ef81c", "bad929a27a36c302a0f7a1bf8b35f74699d4dc46dc52fadc12f8425200076cac", "f0375f7fb68e2f73c33c50e19c8ac052a64bff53", "6d7444e7adbde7a55c4249ae5ea94d4e066b9fe6", edits_12, std::size(edits_12)},
    {"scenario-routing-13", "levels/sp_earthquake/rooftopsniper", "Data/cas_04.cas", 124741273ULL, 28896, "e07e7ebbef51e56a9b1a1e2092ad8376e2ae46887453bc299521604c4f39d658", "5344e6260f3aee47d0eaa596d87aa0ce09cafbe2bc3dc6f05babdd15b8a3bb86", "c093ba5e80e5f510474b53fedc012070d2e4015a", "2037c44a801404732f1db8026b3e09ad2375907a", edits_13, std::size(edits_13)},
    {"console-configuration-14", "levels/sp_earthquake/sp_earthquake/settings_win32", "Data/cas_09.cas", 77043805ULL, 29184, "8b139c6e6a995223ba20b537e8a689e5dbaf314962b300bf3bfa52eaaee13746", "0afbddba55ed56539ddec88fcd2758b4e4f711f42716b8cc294b7851c887ff22", "9336aa4faf511edd614573882eec4465e6fa1b06", "ce4684fbabf05015b10c4ca177cd301317970cd5", edits_14, std::size(edits_14)},
    {"scenario-routing-15", "levels/sp_earthquake2/cafe_sub", "Data/cas_06.cas", 930658711ULL, 24240, "6791e4adf2fc8bd87837f939fe161eed42942b658bd020c8c779044b8aa23472", "f1ff7a1fad8cdb8abdfceff6076f1856a61e0c44a0c736beefb2e7553fc6adbe", "013061a4854c3db91163b535cf0377fa8a0521aa", "b7a1adea53673108695855285fc6ffcd5763a386", edits_15, std::size(edits_15)},
    {"scenario-routing-16", "levels/sp_earthquake2/meatmarket_sub", "Data/cas_02.cas", 800439255ULL, 80096, "d68df6d45f49f669d0323da94ac7b57dab00a929a3e882ef8d45ac5109bd2fc0", "f12c85a5b5b181a35851913ac1c15fa55f45be48ebb696fd73db2b1fd6abb3a3", "6dee45e2f5c675734060c7e3b8a94d12a2fa78b9", "ad76d2193d06f1865c967bc5bdb6f32cab07dfbc", edits_16, std::size(edits_16)},
    {"console-configuration-17", "levels/sp_earthquake2/sp_earthquake2/settings_win32", "Data/cas_10.cas", 471771255ULL, 29184, "3a8b12ee4bcd48f0330d144efdbd91c411e8c7f12287aabedd637c81a1e803a1", "74a00df2c7818eaa5f7af992febd2dde11bbfa248ffab3cbc75a2b3250aa66c2", "27ebdff2eafe016a85ca2b942d505a0febd802b9", "622241a4ae6a0d6dc6c96cc358d8b1e5c3418d35", edits_17, std::size(edits_17)},
    {"console-configuration-18", "levels/sp_finale/sp_finale/settings_win32", "Data/cas_06.cas", 104562438ULL, 29168, "606285f901b996242a66a65dbb3abb9e898ce0ba03aeee4dc836a69a163ac4ad", "e771098d195358d7fe3df79b9af4d3f6fda279cb2d2b38ff214fafea3ac00f30", "4d6deaeaf4fe3d62d02437e009b7a7fca99d9be4", "32fa1cc99c1b639da68fb6fe1de737c1d54a1468", edits_18, std::size(edits_18)},
    {"scenario-routing-19", "levels/sp_finale/trainride_sub", "Data/cas_02.cas", 188490477ULL, 69088, "674c26333f48e82e4d9fb51a1c69d17c90e38c53d90d01cd28ef09f5f9aab595", "5f20506ea4106ae1e75ecca014a1887041670a72d9cb5adf1fd1f90114312a18", "2e7a54497b53b8bdcb98d5cc5d5d1b9339fda22c", "14b6ff66bb66798b12c0f8af02e6715cd1b5f0bc", edits_19, std::size(edits_19)},
    {"scenario-routing-20", "levels/sp_jet/area_fleet", "Data/cas_10.cas", 476278792ULL, 50976, "30550394975b3bef8fa51a3a2d7ccfb41f600b74b31504dba9c6e05e2110ccfe", "c0551089e14c114b2941086034da70952139bb052c004c6da3a8b211e0ba5270", "40b02e89696ec880dfc046f31b8d535197e66e9a", "87e7fb69a4bb50eae8bb17eb52d4b2841908093b", edits_20, std::size(edits_20)},
    {"scenario-routing-21", "levels/sp_jet/area_highway_of_death", "Data/cas_06.cas", 969624071ULL, 194896, "f8ab53fb57b18c91a75cc9d95c1d548bd9af1d5360b6b6a9c5c36350814be8d7", "9d10d347a60310133cc5e01587acafb660f2cd3b8698d56b9c85780fbc9d7efa", "beeb3616583b5cf338910b213c7041783b845602", "6e5e296472027e67ad5ead63007a890a39f943c4", edits_21, std::size(edits_21)},
    {"scenario-routing-22", "levels/sp_jet/sp_jet", "Data/cas_07.cas", 499674255ULL, 73488, "f3193f798d1f8d2fd32e0722c9aee8657f84144a908ff28d9979b9aaee962d6a", "a2a4ca47ab3fca6162e4f11eb3494805f6fc439a49f68155bca6a33a1908b30d", "f2ded77b0de5300032c8ae23d8b6658422b9cd86", "88b7eeb7d40bfedea94a2284b3f772c9a8dbbca7", edits_22, std::size(edits_22)},
    {"console-configuration-23", "levels/sp_jet/sp_jet/settings_win32", "Data/cas_08.cas", 487850443ULL, 29168, "0a114fa5b46eaf64de18bea2b8d35f4335d7dd0f7ac1ca1af5e3e8c51d40d6b3", "30de91475f6444ab160cdb26aadb5345d2e042405d6a114b657015f45f85b6af", "c8f6eacc6c3b4f7b45ca001af01fe3e774c15ed7", "d2250fcdb2f3774ce7997776bcabe131d3312318", edits_23, std::size(edits_23)},
    {"scenario-routing-24", "levels/sp_new_york/level", "Data/cas_05.cas", 822693612ULL, 16928, "861d4bcf03ff2329caa3e295bca39b9b74302a3870224073064754bb348a7aaa", "6c92120902c76767c1e05ebfb419a7bde9396d62c7ec36e9b39538e28ec4d0fc", "a0173df2b5bd311235e28d2f63bcd7e06648d356", "428bf8fd8c3a3e303801953f6c7a7f9b28834633", edits_24, std::size(edits_24)},
    {"console-configuration-25", "levels/sp_new_york/sp_new_york/settings_win32", "Data/cas_02.cas", 330145624ULL, 29184, "f106b959a9dc7e9ad2a64aa753c06679c361b5da510993820507cb70ad987229", "45f1e813769ccdec50d72e42c4f11b494cc5220ab355551ab2011cb7b439b1b8", "c5555266cc1ddaa0d1b9776d99a23c6bac1e63bd", "b72b51ce33e517223948a48928a70fbf59c1bc04", edits_25, std::size(edits_25)},
    {"scenario-routing-26", "levels/sp_new_york/trainride_sub", "Data/cas_06.cas", 971610182ULL, 64496, "c2073687886048988d42dd58cd0ec7714e974fb531cf53a1075a51ac51222c82", "47eea4b4ccb84321296b1d8d4e2aadef43619371df9fe387aab36abdb95ed2d7", "4127c77ece501696c7f76e9f06196aa68ac5c08b", "1152e8a58d61dcfef3669f90f452ecfcdac59853", edits_26, std::size(edits_26)},
    {"console-configuration-27", "levels/sp_paris/sp_paris/settings_win32", "Data/cas_03.cas", 1019705986ULL, 29168, "d2c363ae1cac6aaf95d0b71570c4521520d9bc9cbff853d7c6331a4902921589", "3ec0623417a635e9c43046573ba254ae637b53ee7e2a4c233cb97389fdef8f4d", "36b1a4f98bb9158c5c50a6f4c23fbbeaedb3756b", "8fb965704122b4791d4fcc8d27eec0f07000e87c", edits_27, std::size(edits_27)},
    {"console-configuration-28", "levels/sp_sniper/sp_sniper/settings_win32", "Data/cas_02.cas", 497319914ULL, 29168, "898a0f2dfa78d27bec7b2387aecc22ffa8b57884087854918d4d52e0af1a644b", "1c7340fe7ce5b33122346e32016bc1e4b7bcee2efe47f3f0c8f68f1964a391ea", "ab6fa5c131f2bca573fdbf7a1e7fd39ec2e39186", "a569f8a9dfd2fe7d8641e1265ccdc5d8947e8ae6", edits_28, std::size(edits_28)},
    {"console-configuration-29", "levels/sp_tank/sp_tank/settings_win32", "Data/cas_09.cas", 834910457ULL, 29168, "4b93be60878dd7e5e5ccef8a83e67e382f68f4e29d8c83c370cdc50e0ac3104c", "71df26f0c89fe9285bc8a56356dd87bea3ec50e9ac4a6827fe32590dbdeee61d", "9a3ea53b316706fb742405ee9ac79a7608a82bb3", "8f07b8b6908a0f65c2f4ae872e8f14fe5084b8dc", edits_29, std::size(edits_29)},
    {"console-configuration-30", "levels/sp_tank_b/sp_tank_b/settings_win32", "Data/cas_08.cas", 913130417ULL, 29168, "cde48153ca8e88b2104e721ab4a7dd6812410111f839f7f65dc8b30d489aa6f2", "38da0d051966a35d5b127509fefdc3320782a36f4ed13d593efb9b1ea9e5a863", "f577919403296d085904563e10e279e2bd939ba8", "93113f122685fdf7404df5069ecf2b75181d0347", edits_30, std::size(edits_30)},
    {"scenario-routing-31", "levels/sp_valley/prefabs/userpglogic", "Data/cas_10.cas", 167834728ULL, 12560, "d08ab9f9ba0fa4b6cd351febddc4948f73c780fc82617e668533e88709acdade", "c016688d498d5fc228363ae4c6eab67c5fa1e657d00a8f2e574f44d228249fb2", "931d9fd762b4157bd77ea340952e5e6e6d931d90", "dc0398b62074e579d7005091382b578d53c93e45", edits_31, std::size(edits_31)},
    {"console-configuration-32", "levels/sp_valley/sp_valley/settings_win32", "Data/cas_07.cas", 84950739ULL, 29168, "2faee14be418dde0477651d3c478ceaf93e6218301d2478bb916300451551e59", "558bb1af5c81f72e2d70c387ddda446e1d0b3e73d315c1890c9f9daaa5ba930e", "48a1f3fec68e92b59c4a2c7e07cf9e66bf71df8f", "761a72265a7242997620b2534b219c12b0baa993", edits_32, std::size(edits_32)},
    {"console-configuration-33", "levels/sp_villa/sp_villa/settings_win32", "Data/cas_03.cas", 277881686ULL, 29168, "6aa6bc14474e34d0f23ea881e8aca2bb06a1ab8deba7010e3e0ba58f022d6fed", "6b920988db17ab5aa59af779d730d1d4288834f9232fd228c9bba0de858dc75b", "59c249e9de8e99e512ed81986240a637985fe8da", "7ad70db7a7cdcfa3a8f9c192813e72374415d14a", edits_33, std::size(edits_33)},
    {"scenario-routing-34", "vehicles/common/logicalprefabs/tooltipsair", "Data/cas_08.cas", 84421836ULL, 16192, "82b60392bcf4e7d0fe8979952a8c2cc3e1b0b77ec9169a5888dc8f958c8bc293", "54d32fe2832d5f5a00d3f5030f495c40e00312e72d92a910e477932b26a7e36e", "8f3fbda9c0d79e60e8428e6a25b918b467409843", "7b6fdb1398c7d23548ea06fe803ee3efa445ccca", edits_34, std::size(edits_34)},
    {"scenario-routing-35", "vehicles/common/logicalprefabs/tooltipsland", "Data/cas_05.cas", 111765908ULL, 16752, "19914be4568b9cc7f6689963162dfb0d65edd853667ba14760a5877640a130ca", "9ea46cfdfdea1493d85f44074805921b5512fd6b2874b3cb56b65c32157ed3fe", "71c9369e1e8891f7bb972668c25645f562d337c5", "a91457d2b5ed6590d2bfeec0171aa1c4ae0ceb73", edits_35, std::size(edits_35)},
};

const ArchiveSpec archives[] = {
    {"Data/cas_01.cas", 1074289134ULL},
    {"Data/cas_02.cas", 1073888093ULL},
    {"Data/cas_03.cas", 1164262239ULL},
    {"Data/cas_04.cas", 1073976933ULL},
    {"Data/cas_05.cas", 1076548867ULL},
    {"Data/cas_06.cas", 1073771382ULL},
    {"Data/cas_07.cas", 1073935145ULL},
    {"Data/cas_08.cas", 1073772484ULL},
    {"Data/cas_09.cas", 1073883929ULL},
    {"Data/cas_10.cas", 691682580ULL},
};

const MetadataSpec metadata[] = {
    {"Data/cas.cat", "cbfc6303879937330db292d20aafadbc2d5bd950ef6b62d90315c9cb1b8e1906"},
    {"Data/Win32/default_settings_Win32.sb", "c712ada9840907b0c41ae7eb0a88fd8cac97073a798bbd8883c15d958eb69dad"},
    {"Data/Win32/Globals.sb", "6cb81a327a5db9a060c8fd3a40f7604c7269d2b8eb11bcbd70f0ee2a3e1bcac1"},
    {"Data/Win32/UI.sb", "a31848d3e7194e1161da8b5739cea0f833bfcaa8eb1264e88e7127b34c154319"},
    {"Data/Win32/Levels/FrontEnd/FrontEnd.sb", "4fe63c2bd90235254f70794821a001a147772bf7e87fcf4eb90d42239aa56c4a"},
    {"Data/Win32/Levels/SP_Bank/SP_Bank.sb", "6f78a1e2a9501286e63df8dd9f531e6ef8e03d71047aa388f4dddbfc17c7e755"},
    {"Data/Win32/Levels/SP_Earthquake/SP_Earthquake.sb", "e2494bd688f2364817c44ab445f71925c6c9dc5a5dcb101204817a7b7e8430c0"},
    {"Data/Win32/Levels/SP_Earthquake2/SP_Earthquake2.sb", "02866113cb15e8d72cfc375df2a7dd72a07bd936639ad0a8f35b4ed241ebf08b"},
    {"Data/Win32/Levels/SP_Finale/SP_Finale.sb", "ea40b420ae8f433f1ba6bb84d84017db634156eaad52575b2c8ec33b9d165882"},
    {"Data/Win32/Levels/SP_Jet/SP_Jet.sb", "12a031dfe803f59860d2804cf29b9250b94392ab3945f6bd6123876d4ebf4fa1"},
    {"Data/Win32/Levels/SP_New_York/SP_New_York.sb", "340746819f0fd8767cf2ab4252736d8caf437a4f57b0a1514f5cc38fdf37266a"},
    {"Data/Win32/Levels/SP_Paris/SP_Paris.sb", "13ab780b24a893571f483ed1eb5e133a33ef9afd26ab123f336a553795f935e4"},
    {"Data/Win32/Levels/SP_Sniper/SP_Sniper.sb", "b5ecfe8ba26ecff1579dd76a93af2efd36c0c6a216c656b19ad0c162383076ec"},
    {"Data/Win32/Levels/SP_Tank/SP_Tank.sb", "c5340ca201b5e1772ad6d8a7f7619ec1d4b28fc006a0d445d052b2f425dda2e8"},
    {"Data/Win32/Levels/SP_Tank_b/SP_Tank_b.sb", "4e420644b370ffc948c5aa8c0d5b8218dd7e4d6c1b1a7f6562ab6d4bf671c6f6"},
    {"Data/Win32/Levels/SP_Valley/SP_Valley.sb", "5c2c6b8e359fbbc9471c2a1408a19a72396db1e6257b514ba11cd3ebbea6cc48"},
    {"Data/Win32/Levels/SP_Villa/SP_Villa.sb", "12f2ff58deebcc35f13df5e5c823f03d857d530d48b0bb2596f680a4ca3ae64e"},
};
} // namespace

const ResourceSpec* release_resources() noexcept {
    return resources;
}
std::size_t release_resource_count() noexcept {
    return std::size(resources);
}
const ArchiveSpec* release_archives() noexcept {
    return archives;
}
std::size_t release_archive_count() noexcept {
    return std::size(archives);
}
const MetadataSpec* release_metadata() noexcept {
    return metadata;
}
std::size_t release_metadata_count() noexcept {
    return std::size(metadata);
}
} // namespace bf3::patch