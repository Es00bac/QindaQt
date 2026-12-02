// SPDX-License-Identifier: GPL-3.0-or-later

#include "stub_network_settings_model.h"

#include <qindaqt/apps/settings_appearance/appearance_qml_composition.h>
#include <qindaqt/apps/settings_network/network_settings_model.h>
#include <qindaqt/themes/theme_loader.h>

#include <QtGui/QAccessible>
#include <QtGui/QAccessibleInterface>
#include <QtGui/QColor>
#include <QtCore/QMetaObject>
#include <QtQml/QQmlComponent>
#include <QtQuick/QQuickItem>
#include <QtQuick/QQuickView>
#include <QtTest>

#include <memory>

using QindaQt::Apps::SettingsNetwork::TestSupport::StubNetworkSettingsModel;

namespace {

QQuickItem *findItem(QQuickItem *root, const QString &objectName) {
  if (root == nullptr) {
    return nullptr;
  }
  if (root->objectName() == objectName) {
    return root;
  }
  for (QQuickItem *child : root->childItems()) {
    if (QQuickItem *match = findItem(child, objectName); match != nullptr) {
      return match;
    }
  }
  return nullptr;
}

void attach(QQuickView &view, QQuickItem &page, const QSize size) {
  view.resize(size);
  page.setParentItem(view.contentItem());
  page.setSize(size);
  view.show();
  QCoreApplication::processEvents();
}

} // namespace

class NetworkPageTest final : public QObject {
  Q_OBJECT

private Q_SLOTS:
  void initTestCase();
  void refreshPreservesScrollPosition();
  void rendersTruthAndSecretBoundaryAccessibly();
  void drawsSignalMetersBesideThePercentText();
  void signalMetersShareOneColumn();
  void routesScanConnectDisconnectAndReloadIntents();
  void radioKeyboardRefusalAndConfirmedReadback();
  void showsStaleTruthReadOnlyAndOwnerLossEmpty();
  void keepsCompactFocusVisibleWithoutAPageCloseAction();
  void supportsDocumentPagingKeys();
  void stubMatchesRealModelSurface();

private:
  std::unique_ptr<QQuickView> m_view;
  std::unique_ptr<StubNetworkSettingsModel> m_model;

  std::pair<std::unique_ptr<QObject>, QQuickItem *> createPage(const QSize size);
};

void NetworkPageTest::initTestCase() {
  m_view = std::make_unique<QQuickView>();
  m_view->engine()->addImportPath(QStringLiteral(QINDAQT_QML_IMPORT_PATH));
  QString facadeError;
  auto *facade = QindaQt::Apps::SettingsAppearance::ensureTokenFacade(
      *m_view->engine(), &facadeError);
  QVERIFY2(facade != nullptr, qPrintable(facadeError));
  const auto loaded = QindaQt::Themes::ThemeLoader::fromFile(
      QStringLiteral(QINDAQT_SOURCE_DIR "/data/themes/qinda-dark.json"));
  QVERIFY2(loaded.ok, qPrintable(loaded.error));
  QString publishError;
  QVERIFY2(facade->publish(loaded.theme, {}, &publishError),
           qPrintable(publishError));
}

std::pair<std::unique_ptr<QObject>, QQuickItem *>
NetworkPageTest::createPage(const QSize size) {
  m_model = std::make_unique<StubNetworkSettingsModel>();
  QQmlComponent component(m_view->engine());
  component.loadUrl(QUrl::fromLocalFile(
      QStringLiteral(QINDAQT_NETWORK_PAGE_QML_PATH)));
  if (!component.isReady()) {
    qWarning().noquote() << component.errorString();
    return {};
  }
  QObject *object = component.createWithInitialProperties({
      {QStringLiteral("networkSettings"),
       QVariant::fromValue(static_cast<QObject *>(m_model.get()))},
  });
  if (object == nullptr) {
    qWarning().noquote() << component.errorString();
    return {};
  }
  auto guard = std::unique_ptr<QObject>(object);
  auto *page = qobject_cast<QQuickItem *>(object);
  if (page == nullptr) {
    return {};
  }
  attach(*m_view, *page, size);
  return {std::move(guard), page};
}

void NetworkPageTest::rendersTruthAndSecretBoundaryAccessibly() {
  auto [guard, page] = createPage(QSize(900, 760));
  QVERIFY(page != nullptr);
  QVERIFY(findItem(page, QStringLiteral("networkPageHeading")) != nullptr);
  auto *state = findItem(page, QStringLiteral("networkServiceState"));
  auto *credential =
      findItem(page, QStringLiteral("networkCredentialBoundary"));
  auto *scan = findItem(page, QStringLiteral("networkScanButton"));
  auto *connect = findItem(
      page, QStringLiteral("networkConnect_") + QString(64, u'b'));
  auto *disconnect =
      findItem(page, QStringLiteral("networkDisconnect_wlan0"));
  auto *visibleConnect = findItem(
      page, QStringLiteral("networkConnectVisible_") + QString(64, u'c'));
  auto *visiblePrompt = findItem(
      page, QStringLiteral("networkVisiblePrompt_") + QString(64, u'c'));
  QVERIFY(state != nullptr);
  QVERIFY(credential != nullptr);
  QVERIFY(scan != nullptr);
  QVERIFY(connect != nullptr);
  QVERIFY(disconnect != nullptr);
  QVERIFY(visibleConnect != nullptr);
  QVERIFY(visiblePrompt != nullptr);
  auto *wifiRadio = findItem(page, QStringLiteral("networkRadioWifi"));
  auto *mobileRadio = findItem(page, QStringLiteral("networkRadioMobile"));
  QVERIFY(wifiRadio != nullptr);
  QVERIFY(mobileRadio != nullptr);
  QVERIFY(wifiRadio->isEnabled());
  QVERIFY(mobileRadio->isEnabled());
  QCOMPARE(wifiRadio->property("checked").toBool(), true);
  QCOMPARE(mobileRadio->property("checked").toBool(), false);
  auto *wifiAccessible = QAccessible::queryAccessibleInterface(wifiRadio);
  auto *mobileAccessible = QAccessible::queryAccessibleInterface(mobileRadio);
  QVERIFY(wifiAccessible != nullptr);
  QVERIFY(mobileAccessible != nullptr);
  QVERIFY(wifiAccessible->text(QAccessible::Name).contains(QStringLiteral("Wi-Fi")));
  QVERIFY(mobileAccessible->text(QAccessible::Name).contains(QStringLiteral("Mobile")));
  QVERIFY(scan->isEnabled());
  QVERIFY(connect->isEnabled());
  QVERIFY(disconnect->isEnabled());
  QVERIFY(visibleConnect->isEnabled());
  QVERIFY(visiblePrompt->property("text").toString().contains(
      QStringLiteral("password prompt"), Qt::CaseInsensitive));

  auto *credentialAccessible =
      QAccessible::queryAccessibleInterface(credential);
  auto *scanAccessible = QAccessible::queryAccessibleInterface(scan);
  QVERIFY(credentialAccessible != nullptr);
  QVERIFY(scanAccessible != nullptr);
  QCOMPARE(credentialAccessible->role(), QAccessible::StaticText);
  QVERIFY(credentialAccessible->text(QAccessible::Description)
              .contains(QStringLiteral("credential prompt"),
                        Qt::CaseInsensitive));
  QCOMPARE(scanAccessible->role(), QAccessible::Button);
}

void NetworkPageTest::drawsSignalMetersBesideThePercentText() {
  auto [guard, page] = createPage(QSize(900, 760));
  QVERIFY(page != nullptr);
  const QString guestId(64, u'c');
  auto *cafe = findItem(page, QStringLiteral("networkSignalMeter_") + QString(64, u'd'));
  auto *guest = findItem(page, QStringLiteral("networkSignalMeter_") + guestId);
  QVERIFY(cafe != nullptr);
  QVERIFY(guest != nullptr);
  QVERIFY(guest->isVisible());
  QVERIFY(guest->width() > 0 && guest->height() > 0);
  QCOMPARE(cafe->property("value").toReal(), 72.0);
  QCOMPARE(guest->property("value").toReal(), 61.0);
  QCOMPARE(guest->property("from").toReal(), 0.0);
  QCOMPARE(guest->property("to").toReal(), 100.0);

  // High signal is good: the neutral accent the section's theme bridge fed
  // into Tk.Theme, not a load ramp.
  QQmlComponent probe(m_view->engine());
  probe.setData("import QtQuick\nimport QindaTK as Tk\n"
                "QtObject { property color accent: Tk.Theme.color.accent }\n",
                QUrl());
  std::unique_ptr<QObject> theme(probe.create());
  QVERIFY(theme != nullptr);
  QCOMPARE(guest->property("color").value<QColor>(),
           theme->property("accent").value<QColor>());
  QVERIFY(guest->property("ramp").value<QObject *>() == nullptr);

  auto *accessible = QAccessible::queryAccessibleInterface(guest);
  QVERIFY(accessible != nullptr);
  QCOMPARE(accessible->role(), QAccessible::ProgressBar);
  QCOMPARE(accessible->text(QAccessible::Name),
           QStringLiteral("Signal strength bar, 61 percent"));

  // The percentage text stays beside the bar: nothing is carried by the bar
  // alone.
  QQuickItem *row = guest->parentItem();
  QVERIFY(row != nullptr);
  bool textShown = false;
  for (QQuickItem *child : row->childItems())
    textShown = textShown
        || (child->isVisible() && child->property("text").toString() == QStringLiteral("61%"));
  QVERIFY(textShown);

  // Bound, not copied: a republished reading moves the bar.
  QVariantMap moved = m_model->accessPoints.at(1).toMap();
  moved.insert(QStringLiteral("signalStrength"), 23);
  m_model->accessPoints[1] = moved;
  Q_EMIT m_model->viewChanged();
  QCoreApplication::processEvents();
  guest = findItem(page, QStringLiteral("networkSignalMeter_") + guestId);
  QVERIFY(guest != nullptr);
  QCOMPARE(guest->property("value").toReal(), 23.0);
}

void NetworkPageTest::signalMetersShareOneColumn() {
  auto [guard, page] = createPage(QSize(900, 760));
  QVERIFY(page != nullptr);
  // Vary everything that sits beside a bar: the digits (100% and 5%), Saved
  // versus prompt and Connect, and the prompt's length.
  QVariantMap saved = m_model->accessPoints.at(0).toMap();
  saved.insert(QStringLiteral("signalStrength"), 100);
  QVariantMap weak = m_model->accessPoints.at(1).toMap();
  weak.insert(QStringLiteral("signalStrength"), 5);
  weak.insert(QStringLiteral("promptStatusText"),
              QStringLiteral("A password prompt will appear if the desktop "
                             "password agent is still running when you connect."));
  QVariantMap other = weak;
  other.insert(QStringLiteral("id"), QString(64, u'e'));
  other.insert(QStringLiteral("displayName"),
              QStringLiteral("Library guest network with a long name"));
  other.insert(QStringLiteral("signalStrength"), 61);
  other.insert(QStringLiteral("promptStatusText"), QStringLiteral("Open network."));
  m_model->accessPoints = {saved, weak, other};
  Q_EMIT m_model->viewChanged();
  const QStringList ids{QString(64, u'd'), QString(64, u'c'), QString(64, u'e')};

  // Each meter's (x mapped to the page, width); empty until all are shown.
  const auto geometry = [page, &ids] {
    QList<QPointF> placed;
    for (const QString &id : ids) {
      auto *meter = findItem(page, QStringLiteral("networkSignalMeter_") + id);
      if (meter == nullptr || !meter->isVisible()) return QList<QPointF>{};
      placed.append({meter->mapToItem(page, QPointF(0, 0)).x(), meter->width()});
    }
    return placed;
  };
  const auto describe = [&geometry] {
    QStringList text;
    for (const QPointF &entry : geometry())
      text.append(QStringLiteral("x=%1 width=%2").arg(entry.x()).arg(entry.y()));
    return text.join(QStringLiteral("; "));
  };
  // Wide, then compact. A settled layout keeps each bar inside the page and
  // past the SSID column; a stale one from the previous width fails that.
  for (const qreal width : {900.0, 480.0}) {
    page->setWidth(width);
    const auto aligned = [&geometry, &ids, width] {
      const QList<QPointF> placed = geometry();
      if (placed.size() != ids.size()) return false;
      for (const QPointF &entry : placed) {
        if (entry != placed.first()) return false;
      }
      const QPointF first = placed.first();
      return first.y() > 0 && first.x() > width * 0.25
          && first.x() + first.y() <= width;
    };
    QTRY_VERIFY2(aligned(), qPrintable(describe()));
  }
}

void NetworkPageTest::routesScanConnectDisconnectAndReloadIntents() {
  auto [guard, page] = createPage(QSize(900, 760));
  QVERIFY(page != nullptr);
  auto *reload = findItem(page, QStringLiteral("networkReloadButton"));
  auto *scan = findItem(page, QStringLiteral("networkScanButton"));
  auto *connect = findItem(
      page, QStringLiteral("networkConnect_") + QString(64, u'b'));
  auto *disconnect =
      findItem(page, QStringLiteral("networkDisconnect_wlan0"));
  auto *visibleConnect = findItem(
      page, QStringLiteral("networkConnectVisible_") + QString(64, u'c'));
  QVERIFY(reload != nullptr);
  QVERIFY(scan != nullptr);
  QVERIFY(connect != nullptr);
  QVERIFY(disconnect != nullptr);
  QVERIFY(visibleConnect != nullptr);

  QVERIFY(QMetaObject::invokeMethod(reload, "clicked"));
  QVERIFY(QMetaObject::invokeMethod(scan, "clicked"));
  QVERIFY(QMetaObject::invokeMethod(connect, "clicked"));
  QVERIFY(QMetaObject::invokeMethod(disconnect, "clicked"));
  QVERIFY(QMetaObject::invokeMethod(visibleConnect, "clicked"));
  QCOMPARE(m_model->reloadCount, 1);
  QCOMPARE(m_model->scanCount, 1);
  QCOMPARE(m_model->connectedNetwork, QString(64, u'b'));
  QCOMPARE(m_model->disconnectedDevice, QStringLiteral("wlan0"));
  QCOMPARE(m_model->connectedAccessPoint, QString(64, u'c'));
}

void NetworkPageTest::radioKeyboardRefusalAndConfirmedReadback() {
  auto [guard, page] = createPage(QSize(900, 760));
  QVERIFY(page != nullptr);
  auto *radio = findItem(page, QStringLiteral("networkRadioWifi"));
  QVERIFY(radio != nullptr);
  QVERIFY(radio->isEnabled());
  QCOMPARE(radio->property("checked").toBool(), true);

  m_model->admitRadio = false;
  radio->forceActiveFocus(Qt::TabFocusReason);
  QTRY_COMPARE(m_view->activeFocusItem(), radio);
  QTest::keyClick(m_view.get(), Qt::Key_Space);
  QTRY_COMPARE(m_model->radioSetCount, 1);
  QCOMPARE(m_model->lastRadioKind, 0u);
  QCOMPARE(m_model->lastRadioEnabled, false);
  QTRY_COMPARE(radio->property("checked").toBool(), true);

  m_model->admitRadio = true;
  QTest::keyClick(m_view.get(), Qt::Key_Space);
  QTRY_COMPARE(m_model->radioSetCount, 2);
  QCOMPARE(m_model->lastRadioEnabled, false);
  QTRY_COMPARE(radio->property("checked").toBool(), true);
  QVariantMap row = m_model->radios[0].toMap();
  row[QStringLiteral("softwareEnabled")] = false;
  row[QStringLiteral("statusText")] = QStringLiteral("Off");
  m_model->radios[0] = row;
  Q_EMIT m_model->viewChanged();
  QTRY_VERIFY(findItem(page, QStringLiteral("networkRadioWifi")) != nullptr);
  radio = findItem(page, QStringLiteral("networkRadioWifi"));
  QTRY_COMPARE(radio->property("checked").toBool(), false);
  row[QStringLiteral("controlAvailable")] = false;
  row[QStringLiteral("detailText")] = QStringLiteral("A hardware switch is blocking this radio.");
  m_model->radios[0] = row;
  Q_EMIT m_model->viewChanged();
  QTRY_VERIFY(findItem(page, QStringLiteral("networkRadioWifi")) != nullptr);
  radio = findItem(page, QStringLiteral("networkRadioWifi"));
  QTRY_VERIFY(!radio->isEnabled());
  QCOMPARE(radio->property("checked").toBool(), false);
}

void NetworkPageTest::showsStaleTruthReadOnlyAndOwnerLossEmpty() {
  auto [guard, page] = createPage(QSize(900, 760));
  QVERIFY(page != nullptr);
  m_model->ready = false;
  m_model->degraded = true;
  m_model->stale = true;
  m_model->scanAvailable = false;
  QVariantMap known = m_model->knownNetworks.at(0).toMap();
  known[QStringLiteral("connectAvailable")] = false;
  m_model->knownNetworks[0] = known;
  QVariantMap device = m_model->devices.at(0).toMap();
  device[QStringLiteral("disconnectAvailable")] = false;
  m_model->devices[0] = device;
  m_model->statusText = QStringLiteral("Network information is stale");
  Q_EMIT m_model->viewChanged();
  QCoreApplication::processEvents();

  auto *scan = findItem(page, QStringLiteral("networkScanButton"));
  auto *connect = findItem(
      page, QStringLiteral("networkConnect_") + QString(64, u'b'));
  auto *state = findItem(page, QStringLiteral("networkServiceState"));
  QVERIFY(scan != nullptr);
  QVERIFY(connect != nullptr);
  QVERIFY(state != nullptr);
  QVERIFY(!scan->isEnabled());
  QVERIFY(!connect->isEnabled());
  QCOMPARE(state->property("status").toInt(), 2); // StateCard.Warning

  m_model->stale = false;
  m_model->degraded = false;
  m_model->unavailable = true;
  m_model->serviceOwner.clear();
  m_model->radios.clear();
  m_model->devices.clear();
  m_model->knownNetworks.clear();
  m_model->accessPoints.clear();
  m_model->statusText = QStringLiteral("The network service is unavailable");
  Q_EMIT m_model->viewChanged();
  QCoreApplication::processEvents();
  auto *viewport = findItem(page, QStringLiteral("networkFormViewport"));
  auto *credential =
      findItem(page, QStringLiteral("networkCredentialBoundary"));
  auto *reload = findItem(page, QStringLiteral("networkReloadButton"));
  auto *unavailableState =
      findItem(page, QStringLiteral("networkServiceState"));
  QVERIFY(viewport != nullptr);
  QVERIFY(credential != nullptr);
  QVERIFY(reload != nullptr);
  QVERIFY(unavailableState != nullptr);
  QVERIFY(!viewport->isVisible());
  QVERIFY(!credential->isVisible());
  QVERIFY(!scan->isVisible());
  QCOMPARE(reload->property("text").toString(), QStringLiteral("Try again"));
  QCOMPARE(unavailableState->property("title").toString(),
           QStringLiteral("Network unavailable"));
  // The unavailable recovery block is deliberately top-anchored. The hidden
  // inventory must not retain fill height and push Try again to the window
  // bottom where it is visually detached from the failure notice.
  const qreal stateY = unavailableState->mapToItem(page, 0, 0).y();
  const qreal reloadY = reload->mapToItem(page, 0, 0).y();
  QVERIFY(stateY < page->height() / 3.0);
  QVERIFY(reloadY < page->height() / 2.0);
  QVERIFY(reloadY >= stateY + unavailableState->height());
  QVERIFY(findItem(page, QStringLiteral("networkConnect_") + QString(64, u'b'))
          == nullptr);
}

void NetworkPageTest::keepsCompactFocusVisibleWithoutAPageCloseAction() {
  auto [guard, page] = createPage(QSize(420, 320));
  QVERIFY(page != nullptr);
  auto *scan = findItem(page, QStringLiteral("networkScanButton"));
  auto *connect = findItem(
      page, QStringLiteral("networkConnect_") + QString(64, u'b'));
  auto *viewport = findItem(page, QStringLiteral("networkFormViewport"));
  QVERIFY(scan != nullptr);
  QVERIFY(connect != nullptr);
  QVERIFY(findItem(page, QStringLiteral("networkCloseButton")) == nullptr);
  QVERIFY(viewport != nullptr);
  QCOMPARE(page->property("firstFocusTarget").value<QObject *>(), scan);

  scan->forceActiveFocus(Qt::TabFocusReason);
  QTRY_COMPARE(m_view->activeFocusItem(), scan);
  connect->forceActiveFocus(Qt::TabFocusReason);
  QTRY_COMPARE(m_view->activeFocusItem(), connect);
  QTRY_VERIFY(viewport->property("contentY").toReal() > 0.0);
}

void NetworkPageTest::supportsDocumentPagingKeys() {
  auto [guard, page] = createPage(QSize(420, 320));
  QVERIFY(page != nullptr);
  auto *scan = findItem(page, QStringLiteral("networkScanButton"));
  auto *viewport = findItem(page, QStringLiteral("networkFormViewport"));
  QVERIFY(scan != nullptr);
  QVERIFY(viewport != nullptr);
  scan->forceActiveFocus(Qt::TabFocusReason);
  QTRY_COMPARE(m_view->activeFocusItem(), scan);

  viewport->setProperty("contentY", 0.0);
  QTest::keyClick(m_view.get(), Qt::Key_PageDown);
  QTRY_VERIFY(viewport->property("contentY").toReal() > 0.0);
  QTest::keyClick(m_view.get(), Qt::Key_End, Qt::ControlModifier);
  const qreal maximum = qMax(
      0.0, viewport->property("contentHeight").toReal()
               - viewport->property("height").toReal());
  QTRY_COMPARE(viewport->property("contentY").toReal(), maximum);
  QTest::keyClick(m_view.get(), Qt::Key_PageUp);
  QTRY_VERIFY(viewport->property("contentY").toReal() < maximum);
  QTest::keyClick(m_view.get(), Qt::Key_Home, Qt::ControlModifier);
  QTRY_COMPARE(viewport->property("contentY").toReal(), 0.0);
}

void NetworkPageTest::stubMatchesRealModelSurface() {
  const auto propertySurface = [](const QMetaObject &meta) {
    QStringList surface;
    for (int index = meta.propertyOffset(); index < meta.propertyCount();
         ++index) {
      const QMetaProperty property = meta.property(index);
      surface.append(QString::fromLatin1(property.name()) + u':'
                     + QString::fromLatin1(property.typeName()));
    }
    surface.sort();
    return surface;
  };
  const auto invokableSurface = [](const QMetaObject &meta) {
    QStringList surface;
    for (int index = meta.methodOffset(); index < meta.methodCount(); ++index) {
      const QMetaMethod method = meta.method(index);
      if (method.methodType() == QMetaMethod::Method) {
        surface.append(QString::fromLatin1(method.methodSignature()));
      }
    }
    surface.sort();
    return surface;
  };

  QCOMPARE(propertySurface(
               QindaQt::Apps::SettingsNetwork::NetworkSettingsModel::staticMetaObject),
           propertySurface(StubNetworkSettingsModel::staticMetaObject));
  QCOMPARE(invokableSurface(
               QindaQt::Apps::SettingsNetwork::NetworkSettingsModel::staticMetaObject),
           invokableSurface(StubNetworkSettingsModel::staticMetaObject));
}

void NetworkPageTest::refreshPreservesScrollPosition() {
  auto [guard, page] = createPage(QSize(420, 320));
  auto *viewport = findItem(page, QStringLiteral("networkFormViewport"));
  const auto id = QString(64, u'c');
  const auto name = QStringLiteral("networkConnectVisible_") + id;
  auto *connect = findItem(page, name);
  QVERIFY(viewport != nullptr);
  QVERIFY(connect != nullptr);
  connect->forceActiveFocus(Qt::TabFocusReason);
  QTRY_COMPARE(m_view->activeFocusItem(), connect);
  QTRY_VERIFY(viewport->property("contentY").toReal() > 0.0);
  const qreal position = viewport->property("contentY").toReal();

  auto guest = m_model->accessPoints.takeLast().toMap();
  guest.insert(QStringLiteral("signalStrength"), 94);
  m_model->accessPoints.prepend(guest);
  Q_EMIT m_model->viewChanged();
  QCoreApplication::processEvents();

  QCOMPARE(findItem(page, name), connect);
  QCOMPARE(m_view->activeFocusItem(), connect);
  QCOMPARE(viewport->property("contentY").toReal(), position);
  auto *meter = findItem(page, QStringLiteral("networkSignalMeter_") + id);
  QVERIFY(meter != nullptr);
  QCOMPARE(meter->property("value").toInt(), 94);
}

QTEST_MAIN(NetworkPageTest)
#include "tst_network_page.moc"
