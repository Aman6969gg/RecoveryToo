#include "JournalAnalyzer.h"
#include "Logger.h"

JournalAnalyzer::JournalAnalyzer(DiskManager* disk, QObject* parent)
    : QObject(parent), m_disk(disk) {}

void JournalAnalyzer::analyze(const ParsedSuperblock& sb)
{
    // Journal inode is sb.raw.s_journal_inum (usually inode 8)
    LOG_INFO_CAT("JOURNAL", QString("Journal inode: %1").arg(sb.raw.s_journal_inum));
    // Full JBD2 journal parsing is a Phase 8 feature
}
