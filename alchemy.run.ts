// The site's Cloudflare infrastructure. `bun alchemy deploy --stage prod` builds the page and
// publishes it; any other stage is a scratch copy on workers.dev for trying a change.
import * as Cloudflare from "@alchemy.run/cloudflare";
import * as Alchemy from "alchemy";
import { adopt } from "alchemy/AdoptPolicy";
import { Stage } from "alchemy/Stage";
import * as Effect from "effect/Effect";

const domain = "phong.computer";

export default Alchemy.Stack(
  "portfolio",
  {
    providers: Cloudflare.providers(),
    state: Cloudflare.state(),
  },
  Effect.gen(function* () {
    const prod = (yield* Stage) === "prod";

    // An assets-only Worker: Cloudflare serves every file itself and applies the site's _headers.
    const site = yield* Cloudflare.Website.StaticSite("Site", {
      name: prod ? "phong-computer" : undefined,
      command: "just build-web",
      outdir: "build/web-release/site",
      memo: {
        include: [
          "src/**",
          "tools/**",
          "web/**",
          "CMakeLists.txt",
          "CMakePresets.json",
          "flake.lock",
        ],
      },
      assets: {
        notFoundHandling: "404-page",
      },
      // Production answers only on its own domain, so no workers.dev mirror competes in search.
      // Visitors to www are sent there too.
      domain: prod ? { name: domain, redirects: [`www.${domain}`] } : undefined,
      workersDev: !prod,
    });

    if (prod) {
      // Counts visits by injecting the Web Analytics beacon at the edge; the CSP in _headers
      // allows it. The zone already exists, and a site created by hand before is taken over.
      const zone = Cloudflare.Zone.Zone.lookup({ name: domain });
      yield* Cloudflare.Rum.Site("Analytics", {
        zoneTag: zone.zoneId,
        autoInstall: true,
      }).pipe(adopt(true));

      // Bot detection adds an inline script that differs on every request, so the CSP can't allow it.
      // The site is static files with nothing to protect from bots.
      yield* Cloudflare.BotManagement.BotManagement("Bots", {
        zoneId: zone.zoneId,
        fightMode: false,
        enableJs: false,
      });
    }

    return { url: site.url };
  }),
);
