import type { Tab } from "../api";
import { battery } from "./battery";
import { display } from "./display";
import { knob } from "./knob";
import { lights } from "./lights";
import { microphone } from "./microphone";
import { speaker } from "./speaker";
import type { Test } from "./test";
import { touch } from "./touch";
import { vibration } from "./vibration";

export const TESTS: Record<Tab, Test> = { knob, touch, display, vibration, speaker, microphone, lights, battery };
