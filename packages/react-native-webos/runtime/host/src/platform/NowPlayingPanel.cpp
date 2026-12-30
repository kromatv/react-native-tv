#include "NowPlayingPanel.h"

#include "../threading/MainThread.h"
#include "DBusObject.h"
#include "Mpris.h"

#include <SDL3/SDL_hints.h>

#include <mutex>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

namespace rnwebos {

namespace {

std::string hint(const char *name) {
  const char *value = SDL_GetHint(name);
  return value != nullptr ? value : "";
}

/// The app as a player on the session bus, there while it has a film.
class MprisPanel final : public NowPlayingPanel {
 public:
  explicit MprisPanel(Buttons buttons) : buttons_(std::move(buttons)) {}

  void show(const NowPlaying &film, const std::filesystem::path &artwork) override;
  void clear() override {
    player_.reset();
  }

 private:
  std::optional<MprisFilm> shown();
  DBusDictionary properties(std::string_view interface);
  bool call(std::string_view interface, std::string_view member, const DBusObject::Arguments &arguments);
  bool move(std::string_view member, const DBusObject::Arguments &arguments);

  const std::string id_{hint(SDL_HINT_APP_ID)};
  const std::string name_{hint(SDL_HINT_APP_NAME)};
  const Buttons buttons_;
  std::mutex mutex_;
  std::optional<MprisFilm> film_;
  // Last, so that its thread ends before what it reads.
  std::unique_ptr<DBusObject> player_;
};

bool isSameFilm(const NowPlaying &one, const NowPlaying &other) {
  return one.title == other.title && one.artist == other.artist && one.artwork == other.artwork;
}

void MprisPanel::show(const NowPlaying &film, const std::filesystem::path &artwork) {
  const auto before = shown();
  MprisFilm next{.film = film, .artwork = artwork, .number = 1, .at = MprisFilm::Clock::now()};
  if (before) next.number = before->number + (isSameFilm(before->film, film) ? 0 : 1);
  {
    const std::scoped_lock lock(mutex_);
    film_ = next;
  }
  if (player_ == nullptr) {
    player_ = std::make_unique<DBusObject>(
        std::string(kMprisApp) + "." + id_, kMprisPath,
        DBusObject::Members{
            .properties = [this](const std::string &interface) { return properties(interface); },
            .call = [this](const std::string &interface, const std::string &member,
                           const DBusObject::Arguments &arguments) { return call(interface, member, arguments); },
        });
    return;
  }
  if (auto changed = mprisPlayer(next); !before || mprisPlayer(*before) != changed) {
    player_->propertiesChanged(kMprisPlayer, std::move(changed));
  }
  if (before && before->jumpedTo(next)) player_->emit(kMprisPlayer, "Seeked", {mprisTime(film.position)});
}

std::optional<MprisFilm> MprisPanel::shown() {
  const std::scoped_lock lock(mutex_);
  return film_;
}

DBusDictionary MprisPanel::properties(std::string_view interface) {
  if (interface == kMprisApp) return mprisApp(name_, id_);
  const auto film = shown();
  if (interface != kMprisPlayer || !film) return {};
  auto player = mprisPlayer(*film);
  player.emplace_back("Position", mprisTime(film->positionAt(MprisFilm::Clock::now())));
  return player;
}

bool MprisPanel::call(std::string_view interface, std::string_view member, const DBusObject::Arguments &arguments) {
  if (interface != kMprisPlayer) return false;
  if (member == "Play") {
    runOnMainThread(buttons_.play);
  } else if (member == "Pause" || member == "Stop") {
    runOnMainThread(buttons_.pause);
  } else if (member == "PlayPause") {
    runOnMainThread(buttons_.toggle);
  } else {
    return move(member, arguments);
  }
  return true;
}

bool MprisPanel::move(std::string_view member, const DBusObject::Arguments &arguments) {
  if (arguments.empty()) return member == "Next" || member == "Previous";
  const auto *time = std::get_if<std::int64_t>(&arguments.back());
  if (time == nullptr) return false;
  const double seconds = static_cast<double>(*time) / kMprisSecond;
  if (member == "Seek") {
    runOnMainThread([seekBy = buttons_.seekBy, seconds] { seekBy(seconds); });
    return true;
  }
  if (member != "SetPosition") return false;
  // A place in the film before this one is out of date.
  if (const auto film = shown(); film && arguments.front() == DBusValue(film->path()) && film->holds(seconds)) {
    runOnMainThread([seekTo = buttons_.seekTo, seconds] { seekTo(seconds); });
  }
  return true;
}

} // namespace

std::unique_ptr<NowPlayingPanel> NowPlayingPanel::ofThisComputer(Buttons buttons) {
  return std::make_unique<MprisPanel>(std::move(buttons));
}

} // namespace rnwebos
