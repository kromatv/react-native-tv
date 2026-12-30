ObjC.import('Foundation');
ObjC.import('CoreGraphics');
function run(argv) {
  if (argv[0] === 'move') {
    $.CGEventPost($.kCGHIDEventTap, $.CGEventCreateMouseEvent($(), 5, $.CGPointMake(Number(argv[1]), Number(argv[2])), 0));
    return;
  }
  if (argv[0] === 'click') {
    const at = $.CGPointMake(Number(argv[1]), Number(argv[2]));
    $.CGEventPost($.kCGHIDEventTap, $.CGEventCreateMouseEvent($(), 1, at, 0));
    delay(0.08);
    $.CGEventPost($.kCGHIDEventTap, $.CGEventCreateMouseEvent($(), 2, at, 0));
    return;
  }
  $.NSBundle.bundleWithPath('/System/Library/PrivateFrameworks/MediaRemote.framework/').load;
  ObjC.bindFunction('MRMediaRemoteSendCommand', ['bool', ['int', 'id']]);
  const request = $.NSClassFromString('MRNowPlayingRequest');
  const say = () => {
    const path = request.localNowPlayingPlayerPath;
    const item = request.localNowPlayingItem;
    const client = path && path.client ? ObjC.unwrap(path.client.bundleIdentifier) : 'none';
    const info = item && item.nowPlayingInfo ? item.nowPlayingInfo : undefined;
    const read = (name) => { try { return String(ObjC.unwrap(info.valueForKey('kMRMediaRemoteNowPlayingInfo' + name))); } catch (error) { return 'none'; } };
    console.log(client, 'playing', request.localIsPlaying, ['Title', 'Artist', 'Duration', 'ElapsedTime', 'PlaybackRate'].map((n) => n + '=' + read(n)).join(' '));
  };
  say();
  const send = (command) => { console.log('send', command, $.MRMediaRemoteSendCommand(command, $())); delay(2); say(); };
  send(1);
  send(0);
}
