import "./common/style.css";
import { $, choices } from "./common/dom";
import { startDebug } from "./debug";
import { startTests } from "./hardware-test";
import { closeLibrary, isLibraryActive, openLibrary } from "./ui-library";

const PARTS = { test: "硬體測試", library: "UI library" };

function show(part: keyof typeof PARTS) {
  choices("parts", PARTS, part, show);
  $("hardware-test").hidden = part !== "test";
  if (part === "library") openLibrary();
  else closeLibrary();
}

startTests();
startDebug();
show("test");
// The device can already show the preview, for example after loading this page again
isLibraryActive().then((active) => { if (active) show("library"); });
