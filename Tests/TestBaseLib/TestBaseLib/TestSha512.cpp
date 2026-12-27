#include <string.h>
#include "BaseLib/Sha512.h"
#include "TestLib/Assert.h"


#define TEST_SHA_512_BYTES		1000


struct STestSha512
{
	size			uiLength;
	const char*		szDigest;
};


//Of so many of the bytes that TestSha512Lengths makes.  The lengths are either side of where the message's length no longer
//fits in its last block, and of a whole block.
static const STestSha512	gasTestSha512[] =
{
	{1, "b8244d028981d693af7b456af8efa4cad63d282e19ff14942c246e50d9351d22704a802a71c3580b6370de4ceb293c324a8423342557d4e5c38438f0e36910ee"},
	{111, "d2026b9857418e96d800f55017d1c1566c027453ff240da88f0a25558fabf5d6ffbe00bb14bc04f120af1cac53f21cb4a81765140b9249f52aaab4935079dd94"},
	{112, "4dc754b8985c03b8015b1efd61af5c05828b6d07eecda8d90dd5863f7704bd375905932f2fbdeb4ee1b754a7778e4a0327e7d75b71ae95d1f619136e27564467"},
	{127, "78de13cc28717e3ee7a3cb21b2ecac6d201f32f4a81bc1becdf9de5126e1a0139e25784aeb8baf327cc32f98d54d20e80e61d4d6bff5b37872fdaa645a4f3886"},
	{128, "6e7f10bc87eacc3e98014eaade39e273285ba13c79231361c24c304a8d409018f543a28847fcc829b87fdde605caa5ab5fdb00e296737fa4687d5ee8d130ceea"},
	{129, "cdc5b3e2f22ed03935760389c88672f8b3c867503aff012d5f9653e426c9b530e091356459108edadc8e09a444a50415b30d38f9d75cb8c456fec0ae3ca6901f"},
	{239, "d29cefaac62d3e8acd367abe0804c702a4848773ada2ad537619bc5c29a3a1f0c7d58c639638ede6869cf43536bb0530c2e8cee6b29ac3999e1216b6e88bab4f"},
	{240, "44f1b40dcf17562fc7119b65ea16035838ccb0438092ef3c7ba8011fda5448d6ccff715c5d17e4e399154938c8e89be6cf724018868cac11f383709af4e0d0e5"},
	{256, "ca6e7d0c2e4ae8774b65b1353a44154f9858ff2c6eb8c50c645eb37b39e37ad98184883dddacf1557a791307ad592e31e9d824c2c3e2da33b0f5e5a90d779316"},
	{1000, "85dd8cda6b1c6923829177b7bf06321774aec580cd3524eba9d4521e87d1c72be901d25bdf7e7c50f995254ec6928fb0576afdab17e3d734def58270623ef2b7"},
};


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void AssertSha512(const char* szExpected, const void* pvData, size uiLength)
{
	uint8		auiDigest[SHA_512_DIGEST_SIZE];
	char		szDigest[SHA_512_DIGEST_SIZE * 2 + 1];
	const char*	szDigits;
	size		ui;

	szDigits = "0123456789abcdef";
	Sha512(pvData, uiLength, auiDigest);
	for (ui = 0; ui < SHA_512_DIGEST_SIZE; ui++)
	{
		szDigest[ui * 2] = szDigits[auiDigest[ui] >> 4];
		szDigest[ui * 2 + 1] = szDigits[auiDigest[ui] & 15];
	}
	szDigest[SHA_512_DIGEST_SIZE * 2] = 0;
	AssertString(szExpected, szDigest);
}


//////////////////////////////////////////////////////////////////////////
//
// The standard's own examples, and nothing at all.
//
//////////////////////////////////////////////////////////////////////////
void TestSha512Examples(void)
{
	const char*	szTwoBlocks;

	szTwoBlocks = "abcdefghbcdefghicdefghijdefghijkefghijklfghijklmghijklmnhijklmnoijklmnopjklmnopqklmnopqrlmnopqrsmnopqrstnopqrstu";
	AssertSha512("cf83e1357eefb8bdf1542850d66d8007d620e4050b5715dc83f4a921d36ce9ce47d0d13c5d85f2b0ff8318d2877eec2f63b931bd47417a81a538327af927da3e", NULL, 0);
	AssertSha512("ddaf35a193617abacc417349ae20413112e6fa4e89a97ea20a9eeee64b55d39a2192992a274fc1a836ba3c23a3feebbd454d4423643ce80e2a9ac94fa54ca49f", "abc", 3);
	AssertSha512("8e959b75dae313da8cf4f72814fc143f8f7779c6eb9f7fa17299aeadb6889018501d289e4900f7e4331b99dec4b5433ac7d329eeb6dd26545e96e55b874be909", szTwoBlocks, strlen(szTwoBlocks));
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestSha512Lengths(void)
{
	uint8	auiBytes[TEST_SHA_512_BYTES];
	size	ui;

	for (ui = 0; ui < TEST_SHA_512_BYTES; ui++)
	{
		auiBytes[ui] = (uint8)(ui * 7 + (ui >> 9));
	}
	for (ui = 0; ui < sizeof(gasTestSha512) / sizeof(STestSha512); ui++)
	{
		AssertSha512(gasTestSha512[ui].szDigest, auiBytes, gasTestSha512[ui].uiLength);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestSha512(void)
{
	BeginTests();

	TestSha512Examples();
	TestSha512Lengths();

	TestStatistics();
}
