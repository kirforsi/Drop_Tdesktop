/*
This file is part of Telegram Desktop,
the official desktop application for the Telegram messaging service.

For license and copyright information please follow this link:
https://github.com/telegramdesktop/tdesktop/blob/master/LEGAL
*/
#pragma once

#include "ui/rp_widget.h"

class PeerData;

namespace Info::Profile {

// DropGram profile banner: read-only, no auth, session-only memory cache.
// `done` runs on the main thread with a null image when the peer has no
// banner or when anything fails. Never shows a placeholder.
void LoadDropBanner(not_null<PeerData*> peer, Fn<void(QImage)> done);

} // namespace Info::Profile
