import "./common/style.css";
import { DEMO } from "./common/demo";
import { startDebug } from "./debug";
import { startSettings } from "./settings";

startSettings();
if (!DEMO) startDebug();
