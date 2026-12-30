import "./common/style.css";
import { DEMO } from "./common/demo";
import { translatePage } from "./common/i18n";
import { startDebug } from "./debug";
import { startSettings } from "./settings";

translatePage();
startSettings();
if (!DEMO) startDebug();
