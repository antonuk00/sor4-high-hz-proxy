static const int kExportCount = 60;
extern "C" FARPROC g_origFuncs[];
FARPROC g_origFuncs[60] = { 0 };
static const char* kExportNames[60] = {
    "BCryptAddContextFunction",
    "BCryptAddContextFunctionProvider",
    "BCryptCloseAlgorithmProvider",
    "BCryptConfigureContext",
    "BCryptConfigureContextFunction",
    "BCryptCreateContext",
    "BCryptCreateHash",
    "BCryptCreateMultiHash",
    "BCryptDecapsulate",
    "BCryptDecrypt",
    "BCryptDeleteContext",
    "BCryptDeriveKey",
    "BCryptDeriveKeyCapi",
    "BCryptDeriveKeyPBKDF2",
    "BCryptDestroyHash",
    "BCryptDestroyKey",
    "BCryptDestroySecret",
    "BCryptDuplicateHash",
    "BCryptDuplicateKey",
    "BCryptEncapsulate",
    "BCryptEncrypt",
    "BCryptEnumAlgorithms",
    "BCryptEnumContextFunctionProviders",
    "BCryptEnumContextFunctions",
    "BCryptEnumContexts",
    "BCryptEnumProviders",
    "BCryptEnumRegisteredProviders",
    "BCryptExportKey",
    "BCryptFinalizeKeyPair",
    "BCryptFinishHash",
    "BCryptFreeBuffer",
    "BCryptGenRandom",
    "BCryptGenerateKeyPair",
    "BCryptGenerateSymmetricKey",
    "BCryptGetFipsAlgorithmMode",
    "BCryptGetProperty",
    "BCryptHash",
    "BCryptHashData",
    "BCryptImportKey",
    "BCryptImportKeyPair",
    "BCryptKeyDerivation",
    "BCryptOpenAlgorithmProvider",
    "BCryptProcessMultiOperations",
    "BCryptQueryContextConfiguration",
    "BCryptQueryContextFunctionConfiguration",
    "BCryptQueryContextFunctionProperty",
    "BCryptQueryProviderRegistration",
    "BCryptRegisterConfigChangeNotify",
    "BCryptRegisterProvider",
    "BCryptRemoveContextFunction",
    "BCryptRemoveContextFunctionProvider",
    "BCryptResolveProviders",
    "BCryptSecretAgreement",
    "BCryptSetAuditingInterface",
    "BCryptSetContextFunctionProperty",
    "BCryptSetProperty",
    "BCryptSignHash",
    "BCryptUnregisterConfigChangeNotify",
    "BCryptUnregisterProvider",
    "BCryptVerifySignature"
};
__asm__(".text\n.globl BCryptAddContextFunction\nBCryptAddContextFunction:\njmp *g_origFuncs+0(%rip)\n");
__asm__(".text\n.globl BCryptAddContextFunctionProvider\nBCryptAddContextFunctionProvider:\njmp *g_origFuncs+8(%rip)\n");
__asm__(".text\n.globl BCryptCloseAlgorithmProvider\nBCryptCloseAlgorithmProvider:\njmp *g_origFuncs+16(%rip)\n");
__asm__(".text\n.globl BCryptConfigureContext\nBCryptConfigureContext:\njmp *g_origFuncs+24(%rip)\n");
__asm__(".text\n.globl BCryptConfigureContextFunction\nBCryptConfigureContextFunction:\njmp *g_origFuncs+32(%rip)\n");
__asm__(".text\n.globl BCryptCreateContext\nBCryptCreateContext:\njmp *g_origFuncs+40(%rip)\n");
__asm__(".text\n.globl BCryptCreateHash\nBCryptCreateHash:\njmp *g_origFuncs+48(%rip)\n");
__asm__(".text\n.globl BCryptCreateMultiHash\nBCryptCreateMultiHash:\njmp *g_origFuncs+56(%rip)\n");
__asm__(".text\n.globl BCryptDecapsulate\nBCryptDecapsulate:\njmp *g_origFuncs+64(%rip)\n");
__asm__(".text\n.globl BCryptDecrypt\nBCryptDecrypt:\njmp *g_origFuncs+72(%rip)\n");
__asm__(".text\n.globl BCryptDeleteContext\nBCryptDeleteContext:\njmp *g_origFuncs+80(%rip)\n");
__asm__(".text\n.globl BCryptDeriveKey\nBCryptDeriveKey:\njmp *g_origFuncs+88(%rip)\n");
__asm__(".text\n.globl BCryptDeriveKeyCapi\nBCryptDeriveKeyCapi:\njmp *g_origFuncs+96(%rip)\n");
__asm__(".text\n.globl BCryptDeriveKeyPBKDF2\nBCryptDeriveKeyPBKDF2:\njmp *g_origFuncs+104(%rip)\n");
__asm__(".text\n.globl BCryptDestroyHash\nBCryptDestroyHash:\njmp *g_origFuncs+112(%rip)\n");
__asm__(".text\n.globl BCryptDestroyKey\nBCryptDestroyKey:\njmp *g_origFuncs+120(%rip)\n");
__asm__(".text\n.globl BCryptDestroySecret\nBCryptDestroySecret:\njmp *g_origFuncs+128(%rip)\n");
__asm__(".text\n.globl BCryptDuplicateHash\nBCryptDuplicateHash:\njmp *g_origFuncs+136(%rip)\n");
__asm__(".text\n.globl BCryptDuplicateKey\nBCryptDuplicateKey:\njmp *g_origFuncs+144(%rip)\n");
__asm__(".text\n.globl BCryptEncapsulate\nBCryptEncapsulate:\njmp *g_origFuncs+152(%rip)\n");
__asm__(".text\n.globl BCryptEncrypt\nBCryptEncrypt:\njmp *g_origFuncs+160(%rip)\n");
__asm__(".text\n.globl BCryptEnumAlgorithms\nBCryptEnumAlgorithms:\njmp *g_origFuncs+168(%rip)\n");
__asm__(".text\n.globl BCryptEnumContextFunctionProviders\nBCryptEnumContextFunctionProviders:\njmp *g_origFuncs+176(%rip)\n");
__asm__(".text\n.globl BCryptEnumContextFunctions\nBCryptEnumContextFunctions:\njmp *g_origFuncs+184(%rip)\n");
__asm__(".text\n.globl BCryptEnumContexts\nBCryptEnumContexts:\njmp *g_origFuncs+192(%rip)\n");
__asm__(".text\n.globl BCryptEnumProviders\nBCryptEnumProviders:\njmp *g_origFuncs+200(%rip)\n");
__asm__(".text\n.globl BCryptEnumRegisteredProviders\nBCryptEnumRegisteredProviders:\njmp *g_origFuncs+208(%rip)\n");
__asm__(".text\n.globl BCryptExportKey\nBCryptExportKey:\njmp *g_origFuncs+216(%rip)\n");
__asm__(".text\n.globl BCryptFinalizeKeyPair\nBCryptFinalizeKeyPair:\njmp *g_origFuncs+224(%rip)\n");
__asm__(".text\n.globl BCryptFinishHash\nBCryptFinishHash:\njmp *g_origFuncs+232(%rip)\n");
__asm__(".text\n.globl BCryptFreeBuffer\nBCryptFreeBuffer:\njmp *g_origFuncs+240(%rip)\n");
__asm__(".text\n.globl BCryptGenRandom\nBCryptGenRandom:\njmp *g_origFuncs+248(%rip)\n");
__asm__(".text\n.globl BCryptGenerateKeyPair\nBCryptGenerateKeyPair:\njmp *g_origFuncs+256(%rip)\n");
__asm__(".text\n.globl BCryptGenerateSymmetricKey\nBCryptGenerateSymmetricKey:\njmp *g_origFuncs+264(%rip)\n");
__asm__(".text\n.globl BCryptGetFipsAlgorithmMode\nBCryptGetFipsAlgorithmMode:\njmp *g_origFuncs+272(%rip)\n");
__asm__(".text\n.globl BCryptGetProperty\nBCryptGetProperty:\njmp *g_origFuncs+280(%rip)\n");
__asm__(".text\n.globl BCryptHash\nBCryptHash:\njmp *g_origFuncs+288(%rip)\n");
__asm__(".text\n.globl BCryptHashData\nBCryptHashData:\njmp *g_origFuncs+296(%rip)\n");
__asm__(".text\n.globl BCryptImportKey\nBCryptImportKey:\njmp *g_origFuncs+304(%rip)\n");
__asm__(".text\n.globl BCryptImportKeyPair\nBCryptImportKeyPair:\njmp *g_origFuncs+312(%rip)\n");
__asm__(".text\n.globl BCryptKeyDerivation\nBCryptKeyDerivation:\njmp *g_origFuncs+320(%rip)\n");
__asm__(".text\n.globl BCryptOpenAlgorithmProvider\nBCryptOpenAlgorithmProvider:\njmp *g_origFuncs+328(%rip)\n");
__asm__(".text\n.globl BCryptProcessMultiOperations\nBCryptProcessMultiOperations:\njmp *g_origFuncs+336(%rip)\n");
__asm__(".text\n.globl BCryptQueryContextConfiguration\nBCryptQueryContextConfiguration:\njmp *g_origFuncs+344(%rip)\n");
__asm__(".text\n.globl BCryptQueryContextFunctionConfiguration\nBCryptQueryContextFunctionConfiguration:\njmp *g_origFuncs+352(%rip)\n");
__asm__(".text\n.globl BCryptQueryContextFunctionProperty\nBCryptQueryContextFunctionProperty:\njmp *g_origFuncs+360(%rip)\n");
__asm__(".text\n.globl BCryptQueryProviderRegistration\nBCryptQueryProviderRegistration:\njmp *g_origFuncs+368(%rip)\n");
__asm__(".text\n.globl BCryptRegisterConfigChangeNotify\nBCryptRegisterConfigChangeNotify:\njmp *g_origFuncs+376(%rip)\n");
__asm__(".text\n.globl BCryptRegisterProvider\nBCryptRegisterProvider:\njmp *g_origFuncs+384(%rip)\n");
__asm__(".text\n.globl BCryptRemoveContextFunction\nBCryptRemoveContextFunction:\njmp *g_origFuncs+392(%rip)\n");
__asm__(".text\n.globl BCryptRemoveContextFunctionProvider\nBCryptRemoveContextFunctionProvider:\njmp *g_origFuncs+400(%rip)\n");
__asm__(".text\n.globl BCryptResolveProviders\nBCryptResolveProviders:\njmp *g_origFuncs+408(%rip)\n");
__asm__(".text\n.globl BCryptSecretAgreement\nBCryptSecretAgreement:\njmp *g_origFuncs+416(%rip)\n");
__asm__(".text\n.globl BCryptSetAuditingInterface\nBCryptSetAuditingInterface:\njmp *g_origFuncs+424(%rip)\n");
__asm__(".text\n.globl BCryptSetContextFunctionProperty\nBCryptSetContextFunctionProperty:\njmp *g_origFuncs+432(%rip)\n");
__asm__(".text\n.globl BCryptSetProperty\nBCryptSetProperty:\njmp *g_origFuncs+440(%rip)\n");
__asm__(".text\n.globl BCryptSignHash\nBCryptSignHash:\njmp *g_origFuncs+448(%rip)\n");
__asm__(".text\n.globl BCryptUnregisterConfigChangeNotify\nBCryptUnregisterConfigChangeNotify:\njmp *g_origFuncs+456(%rip)\n");
__asm__(".text\n.globl BCryptUnregisterProvider\nBCryptUnregisterProvider:\njmp *g_origFuncs+464(%rip)\n");
__asm__(".text\n.globl BCryptVerifySignature\nBCryptVerifySignature:\njmp *g_origFuncs+472(%rip)\n");
