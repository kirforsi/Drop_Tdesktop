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

// Session-only. Null image value means "this peer has no banner".
[[nodiscard]] std::map<qint64, QImage> &Cache() {
	static auto cache = std::map<qint64, QImage>();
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

void Load(qint64 id, Fn<void(QImage)> done) {
	const auto path = QString::number(id);
	Fetch(path + ".json", [=](QByteArray json) {
		const auto object = QJsonDocument::fromJson(json).object();
		if (object.isEmpty()) {
			// Failed request or bad JSON: show nothing, cache nothing.
			done(QImage());
			return;
		}
		const auto gif = object.value("gif").toBool();
		const auto png = object.value("png").toBool();
		if (!gif && !png) {
			Cache()[id] = QImage();
			done(QImage());
			return;
		}
		// GIF: the first frame is used for now (animation is optional).
		Fetch(path + (gif ? ".gif" : ".png"), [=](QByteArray bytes) {
			auto image = QImage::fromData(bytes);
			if (image.isNull()) {
				done(QImage());
				return;
			}
			Cache()[id] = image;
			done(image);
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

void LoadDropBanner(not_null<PeerData*> peer, Fn<void(QImage)> done) {
	const auto id = DropBannerId(peer);
	const auto i = Cache().find(id);
	if (i != Cache().end()) {
		done(i->second);
		return;
	}
	Load(id, std::move(done));
}

} // namespace Info::Profile
