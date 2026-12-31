/*
This file is part of Telegram Desktop,
the official desktop application for the Telegram messaging service.

For license and copyright information please follow this link:
https://github.com/telegramdesktop/tdesktop/blob/master/LEGAL
*/
#include "info/profile/info_profile_banner.h"

#include "data/data_peer.h"
#include "data/data_peer_id.h"

#include <QtCore/QJsonDocument>
#include <QtCore/QJsonObject>
#include <QtCore/QUrl>
#include <QtNetwork/QNetworkAccessManager>
#include <QtNetwork/QNetworkReply>
#include <QtNetwork/QNetworkRequest>

namespace Info::Profile {
namespace {

constexpr auto kBaseUrl = "https://png.dropgrams.com/";
constexpr auto kTimeoutMs = 10000;

// Session-only. An empty DropBanner means "this peer has no banner".
[[nodiscard]] std::map<qint64, DropBanner> &Cache() {
	static auto cache = std::map<qint64, DropBanner>();
	return cache;
}

[[nodiscard]] QNetworkAccessManager *Manager() {
	// Lives for the whole app session on purpose.
	static auto manager = new QNetworkAccessManager();
	return manager;
}

// Any transport error, timeout, or non-200 gives an empty byte array.
void Fetch(const QString &path, Fn<void(QByteArray)> done) {
	auto request = QNetworkRequest(QUrl(QString::fromLatin1(kBaseUrl) + path));
	request.setTransferTimeout(kTimeoutMs);
	const auto reply = Manager()->get(request);
	QObject::connect(reply, &QNetworkReply::finished, [=] {
		const auto status = reply->attribute(
			QNetworkRequest::HttpStatusCodeAttribute).toInt();
		const auto ok = (reply->error() == QNetworkReply::NoError)
			&& (status == 200);
		done(ok ? reply->readAll() : QByteArray());
		reply->deleteLater();
	});
}

void Load(qint64 id, Fn<void(DropBanner)> done) {
	const auto path = QString::number(id);
	Fetch(path + ".json", [=](QByteArray json) {
		const auto object = QJsonDocument::fromJson(json).object();
		if (object.isEmpty()) {
			// Failed request or bad JSON: show nothing, cache nothing.
			done(DropBanner());
			return;
		}
		const auto gif = object.value("gif").toBool();
		const auto png = object.value("png").toBool();
		if (!gif && !png) {
			Cache()[id] = DropBanner();
			done(DropBanner());
			return;
		}
		Fetch(path + (gif ? ".gif" : ".png"), [=](QByteArray bytes) {
			if (bytes.isEmpty()) {
				done(DropBanner());
				return;
			}
			const auto banner = DropBanner{ bytes, gif };
			Cache()[id] = banner;
			done(banner);
		});
	});
}

} // namespace

qint64 DropBannerId(not_null<PeerData*> peer) {
	const auto id = peer->id;
	if (peer->isUser()) {
		return qint64(peerToUser(id).bare);
	} else if (peer->isChat()) {
		return -qint64(peerToChat(id).bare);
	}
	return -1000000000000LL - qint64(peerToChannel(id).bare);
}

void LoadDropBanner(not_null<PeerData*> peer, Fn<void(DropBanner)> done) {
	const auto id = DropBannerId(peer);
	const auto i = Cache().find(id);
	if (i != Cache().end()) {
		done(i->second);
		return;
	}
	Load(id, std::move(done));
}

} // namespace Info::Profile
