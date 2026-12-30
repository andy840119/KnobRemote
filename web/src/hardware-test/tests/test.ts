import type { DeviceEvent, State } from "../api";
import type { Shapes } from "../../common/drawing";

/** One test of the list. Its texts and buttons are in index.html, in the part with the same `data-tab`. */
export interface Test {
  name: string;
  /** Which entries its log shows. Without it, the test has no log. */
  log?: string[];
  /** The same picture as on the device */
  picture(state: State): Shapes;
  /** Connects the buttons, once */
  setup?(): void;
  /** Gets every new event, also while another test is shown */
  event?(event: DeviceEvent): void;
  /** Gets every answer of the device, after its events */
  update?(state: State, hasEvents: boolean): void;
  /** The user has started the tests: forget what was measured before */
  started?(): void;
  /** The device has started again */
  restarted?(): void;
  /** Updates its part of the page */
  draw?(state: State): void;
}
