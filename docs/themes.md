# Visual themes

The style selector is available on regular project and blog pages. On a fresh tab session with no saved preference, the head script picks Web 1.0 or Cyberpunk with equal probability before the first paint. Session storage keeps that choice stable across pages. Choosing one of the four themes saves it for later visits. Random on entry clears the fixed preference. Alternate advances through the four styles on navigation. With JavaScript disabled the HTML uses the fallback in web.site. The plain blog at /text/ has its own script-free template.

| Theme | Layout and controls | Reference |
| --- | --- | --- |
| Web 1.0 | Centered directory, blue sidebar, cream listings, circular play control and compact editorial headings. | [WFMU](https://wfmu.org/) |
| Neobrutalism | Blue grid, green star shapes and black outlines. The primary button moves into its four-pixel shadow on hover. | [Neobrutalism Components](https://www.neobrutalism.dev/) |
| Cyberpunk | Yellow showcase, dark panels, condensed uppercase headings, angular buttons and inverted navigation states. | [Cyberpunk](https://www.cyberpunk.net/es/en/) |
| Material 3 | Tonal surfaces, a desktop navigation rail, rounded cards, pill buttons and pointer ripples. Navigation moves above the content on narrow screens. | [Material Design 3](https://m3.material.io/) |

Edit theme/site.css for presentation, theme/theme.js for preferences and tools/web/render.hpp for shared markup. Change the theme attribute on the existing document to keep the player mounted. Reduced-motion preferences disable animations and transitions. Regenerate and verify the site after editing the sources.

## Reading styles

Blog and project body text and footers follow the active theme. Web 1.0 uses the standard static body text. Neobrutalism gives the lead paragraph extra weight and adds a solid margin rule. Material 3 uses a softer tonal color and a more generous line height. Cyberpunk uses locally hosted Barlow fonts, yellow leads, dark surfaces and hazard stripes below article titles.

In Cyberpunk, selected words briefly split into cyan and magenta shadows on a 13-second cycle. Selected paragraphs shift by one pixel on a separate 19-second cycle. The effects operate on the original text so copying, searching and assistive reading use one copy of each paragraph. Reduced-motion mode keeps the typography and colors and disables the animation. The plain blog at /text/ has a separate HTML rendering path.
