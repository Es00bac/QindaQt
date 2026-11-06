// SPDX-License-Identifier: LGPL-3.0-or-later
// Pure remembered-approval policy (ADR-0446): identity, id, record codec and
// the exact-set rule that decides whether a bind may skip the prompt.
#include "shortcut_approval.h"
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QUuid>
#include <QtTest>
using namespace QindaQt::Services::Portal;
namespace {
const QString session = QStringLiteral(
    "/org/freedesktop/portal/desktop/session/1_42/gabbee_session_shortcuts");
ShortcutDrafts gabbee() {
  return {{"dictation_push_to_talk", "Gabbee dictation push to talk", QKeySequence("Media Next")},
          {"command_push_to_talk", "Gabbee command push to talk", QKeySequence("Media Stop")}};
}
} // namespace
class ShortcutApprovalTest : public QObject {
  Q_OBJECT
private Q_SLOTS:
  void identityIsPerApplicationNeverPerConnection() {
    QCOMPARE(shortcutApprovalIdentity({}, session), QStringLiteral("token:gabbee_session_shortcuts"));
    // A later run reconnects with a new unique name; the identity holds.
    QCOMPARE(shortcutApprovalIdentity({}, QString(session).replace("1_42", "1_9001")),
             shortcutApprovalIdentity({}, session));
    QCOMPARE(shortcutApprovalIdentity("org.example.App", session), QStringLiteral("app:org.example.App"));
    const auto id = shortcutApprovalId(shortcutApprovalIdentity({}, session));
    const QUuid uuid(id);
    QVERIFY(!uuid.isNull());
    QCOMPARE(uuid.version(), QUuid::Sha1);
    QCOMPARE(uuid.toString(QUuid::WithoutBraces), id);
    QCOMPARE(shortcutApprovalId(QStringLiteral("token:gabbee_session_shortcuts")), id);
    QVERIFY(shortcutApprovalId(QStringLiteral("app:org.example.App")) != id);
  }
  void recordRoundTripKeepsTheUsersChoice() {
    auto chosen = gabbee();
    chosen[1].key = QKeySequence("Ctrl+Alt+D");
    chosen[0].key = {};
    const auto approval = shortcutApproval("token:gabbee_session_shortcuts", gabbee(), chosen);
    const auto decoded = decodeShortcutApproval(encodeShortcutApproval(approval));
    QVERIFY(decoded);
    QCOMPARE(decoded->identity, QStringLiteral("token:gabbee_session_shortcuts"));
    QCOMPARE(decoded->shortcuts.size(), 2);
    QCOMPARE(decoded->shortcuts[0].preferred, QKeySequence("Media Next"));
    QVERIFY(decoded->shortcuts[0].chosen.isEmpty());
    QCOMPARE(decoded->shortcuts[1].chosen, QKeySequence("Ctrl+Alt+D"));
  }
  void malformedRecordsAreNotRemembered() {
    const auto good = QJsonDocument::fromJson(
                          encodeShortcutApproval(shortcutApproval("token:t", gabbee(), gabbee())).toUtf8())
                          .object();
    const auto encode = [](const QJsonObject &object) {
      return QString::fromUtf8(QJsonDocument(object).toJson(QJsonDocument::Compact));
    };
    QVERIFY(decodeShortcutApproval(encode(good)));
    QVERIFY(!decodeShortcutApproval(QStringLiteral("not json")));
    auto future = good; future["version"] = 2;
    QVERIFY(!decodeShortcutApproval(encode(future)));
    auto extra = good; extra["extra"] = true;
    QVERIFY(!decodeShortcutApproval(encode(extra)));
    auto rows = good.value("shortcuts").toArray();
    auto duplicate = good; duplicate["shortcuts"] = QJsonArray{rows[0], rows[0]};
    QVERIFY(!decodeShortcutApproval(encode(duplicate)));
    auto row = rows[0].toObject(); row["chosen"] = "UnknownBogus+S";
    auto badKey = good; badKey["shortcuts"] = QJsonArray{row};
    QVERIFY(!decodeShortcutApproval(encode(badKey)));
    QVERIFY(!decodeShortcutApproval(QString(70000, QLatin1Char(' '))));
  }
  void onlyTheSameSetSkipsThePrompt() {
    auto chosen = gabbee();
    chosen[0].key = QKeySequence("F9");
    const auto approval = shortcutApproval("token:t", gabbee(), chosen);
    // Same set in another order: allowed, in the requested order.
    const ShortcutDrafts reordered{gabbee()[1], gabbee()[0]};
    const auto selected = rememberedSelection(reordered, approval);
    QVERIFY(selected);
    QCOMPARE(selected->at(0).id, QStringLiteral("command_push_to_talk"));
    QCOMPARE(selected->at(1).key, QKeySequence("F9"));
    auto changedTrigger = gabbee(); changedTrigger[0].key = QKeySequence("F10");
    QVERIFY(!rememberedSelection(changedTrigger, approval));
    auto changedText = gabbee(); changedText[1].description = "Something else";
    QVERIFY(!rememberedSelection(changedText, approval));
    QVERIFY(!rememberedSelection({gabbee()[0]}, approval));
    auto added = gabbee(); added.append({"new_action", "New action", {}});
    QVERIFY(!rememberedSelection(added, approval));
    QVERIFY(!rememberedSelection({}, shortcutApproval("token:t", {}, {})));
  }
  void changedSetPrefillsOnlyUnchangedRows() {
    auto chosen = gabbee();
    chosen[1].key = QKeySequence("Ctrl+Alt+D");
    const auto approval = shortcutApproval("token:t", gabbee(), chosen);
    auto requested = gabbee();
    requested[0].key = QKeySequence("F9");
    const auto prefilled = prefilledDrafts(requested, requested, approval);
    QCOMPARE(prefilled[0].key, QKeySequence("F9"));
    QCOMPARE(prefilled[1].key, QKeySequence("Ctrl+Alt+D"));
  }
};
QTEST_GUILESS_MAIN(ShortcutApprovalTest)
#include "tst_shortcut_approval.moc"
