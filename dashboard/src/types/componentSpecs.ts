/** Which build(s) a component/connection belongs to — see docs/CONNECTIONS.md#two-ways-to-build-this. */
export type BuildProfile = "current" | "voltage";
export type ProfileTag = BuildProfile | "both";

export interface ComponentPin {
  pin: string;
  function: string;
  connectsTo: string[];
}

export interface ComponentSpec {
  id: string;
  name: string;
  category: string;
  summary: string;
  specs: Record<string, string>;
  pins: ComponentPin[];
  notes?: string;
  profile: ProfileTag;
}

export interface WiringEntry {
  from: string;
  to: string;
  signal: string;
  color: string;
  profile: ProfileTag;
}

export interface ComponentSpecsFile {
  components: ComponentSpec[];
  wiring: WiringEntry[];
}

export function matchesProfile(tag: ProfileTag, profile: BuildProfile): boolean {
  return tag === "both" || tag === profile;
}
