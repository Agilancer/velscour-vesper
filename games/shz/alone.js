// Secret Handshake Z on a console: everybody sits at one screen. This stands where its src/net/lan.js does when it is packed (shelf/shz/build.sh): it says what the game asks of that, and there is no network behind it.
export class Lan {
  constructor(app) { this.app = app; this.on = false; this.role = null; this.off = false; this.url = ''; this.vault = []; this.guests = new Map(); this.offers = []; this.guest = false; }
  async look() {} async saves() {} tick() {} stop() {} moved() {} host() {} tell() {} add() {} join() {} people() { return []; } lines() { return []; }
}
