/*
 * Qt port portions Copyright (c) 2026 Forrest Cowcat.
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * Based on LMMS (GNU GPL version 2 or later).
 * Third-party libraries used by this port (Qt, ...) remain
 * the copyright of their original authors, under their own licenses.
 *
 * 如果我是dj 你会爱我吗
 * If I were a DJ, would you love me?
 *
 * @forrestcowcat | Spotify: ... | ASOT 1251: ...
 * https://open.spotify.com/artist/3eb84Zpkfx3p3G3XPa1Gjz
 * https://www.youtube.com/watch?v=rkD7QUqlqDw
 * "To John Ioannidis, your code fire burns forever in this repository."
 */
// bank_test <work dir> <preset a> <preset b>: Zyn Bank file handling (new bank, load bank, rescan,
// rename, save to slot, clear slot) with a non-ASCII folder name.
#include "LocalZynAddSubFx.h"
#include "Misc/Bank.h"
#include "Misc/Config.h"
#include "Misc/Util.h"
#include "Misc/Master.h"
#include "Misc/Part.h"
#include <filesystem>
#include <iostream>
namespace fs = std::filesystem;
static fs::path u8(const std::string& s) { return fs::path(std::u8string(s.begin(), s.end())); }
int main(int argc, char** argv)
{
	const std::string work = argv[1];
	fs::remove_all(u8(work)); fs::create_directories(u8(work + "/root"));
	lmms::LocalZynAddSubFx z; // initialises config and synth
	config.cfg.bankRootDirList[0] = work + "/root/";
	for (int i = 1; i < MAX_BANK_ROOT_DIRS; ++i) { config.cfg.bankRootDirList[i].clear(); }
	Bank bank;
	int fails = 0;
	auto check = [&](bool ok, const char* what) { std::cout << (ok ? "PASS " : "FAIL ") << what << std::endl; fails += !ok; };
	const int r = bank.newbank("测试 bank");
	fs::create_directories(u8(work + "/root/测试 bank")); // so the later checks still run when newbank failed
	check(r == 0, "newbank in an existing root folder returns 0");
	check(fs::exists(u8(work + "/root/测试 bank/.bankdir")), "new bank folder and .bankdir marker exist");
	check(bank.newbank("测试 bank") != 0, "newbank refuses a folder that already exists");
	fs::copy_file(argv[2], u8(work + "/root/测试 bank/0001-甲.xiz"));
	fs::copy_file(argv[3], u8(work + "/root/测试 bank/0005-乙.xiz"));
	check(bank.loadbank(work + "/root/测试 bank") == 0, "loadbank on a non-ASCII folder");
	check(!bank.emptyslot(0) && bank.getname(0) == "甲", "slot 1 = 甲");
	check(!bank.emptyslot(4) && bank.getname(4) == "乙", "slot 5 = 乙");
	check(bank.emptyslot(1), "slot 2 empty");
	std::cout << "PADsynth used: slot1=" << bank.isPADsynth_used(0) << " slot5=" << bank.isPADsynth_used(4) << std::endl;
	bank.rescanforbanks();
	bool found = false;
	for (const auto& b : bank.banks) { if (b.name == "测试 bank") { found = true; } }
	check(found, "rescanforbanks finds the new bank");
	bank.setname(4, "丙", -1);
	check(fs::exists(u8(work + "/root/测试 bank/0005-___.xiz")) && !fs::exists(u8(work + "/root/测试 bank/0005-乙.xiz")) && bank.getname(4) == "丙", "rename slot 5 to 丙 renames the file (Zyn writes non-ASCII as _)");
	Part* part = z.master()->part[0];
	bank.loadfromslot(0, part);
	check(std::string(reinterpret_cast<char*>(part->Pname)).size() > 0, "load slot 1 into a part");
	bank.savetoslot(9, part);
	check(!bank.emptyslot(9) && fs::exists(u8(work + "/root/测试 bank/0010-" + std::string(reinterpret_cast<char*>(part->Pname)) + ".xiz")), "save part to slot 10 writes the file");
	bank.clearslot(9);
	check(bank.emptyslot(9), "clear slot 10");
	std::cout << (fails ? "FAILED " : "ALL PASSED ") << fails << "\n";
	return fails != 0;
}
