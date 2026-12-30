#pragma once

namespace rnwebos::testing {

// Made once with minisign 0.11, whose secret key was thrown away.
constexpr const char *kInstaller = "the installer";
constexpr const char *kPublicKey = "RWRLVL34s6tnGz4IOevd5CSXjNGS2C04nnT6HU5nlUPWC9H2SXdIYqvC";
constexpr const char *kOtherPublicKey = "RWS9uMi/+aZNop/kyLp38qh5VGF/D/EujVRYShzhoaOXSgXOfomhDG/E";
constexpr const char *kComment = "timestamp:1798532099\tfile:setup.exe\tversion:1.3.0";
constexpr const char *kSignature =
    "untrusted comment: signature from minisign secret key\n"
    "RURLVL34s6tnG68grM0Zm+AxESw8H/uIF9GfJ3PLxbSDkXkIM4pts+nDWtKZ/qgdIEtm70BiMl3ITinJN9FV3IQbXSpKbltBMg8=\n"
    "trusted comment: timestamp:1798532099\tfile:setup.exe\tversion:1.3.0\n"
    "To0VI492SbQpk+TLcMsYxtByAlIearQpaIeZ4+2rtHsQt+Kodxm0vs+i1BwqnF1mIe/2KPwVcxar2hoWUwKIAA==\n";
constexpr const char *kSignatureOfTheWholeFile =
    "untrusted comment: signature from minisign secret key\n"
    "RWRLVL34s6tnG9XPEGeZhusSCjCPjIsp7F8WBtciPfjrFrckP1RHhcx1pg+UEzrltuCpcOejAIv3DmFTynFYrbejHG6MdTf62AQ=\n"
    "trusted comment: legacy\n"
    "CrtGHkyNmrwURHCAs2cSaetfDEcla/1Gh3C1oiMb/BtJ5LFZYJOhWCmGd12mEJ9EMhup17ew0VBKUF8jGWb7Bg==\n";

} // namespace rnwebos::testing
