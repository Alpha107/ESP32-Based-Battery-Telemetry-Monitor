import specsJson from "../../../shared/componentSpecs.json";
import {
  matchesProfile,
  type BuildProfile,
  type ComponentSpec,
  type ComponentSpecsFile,
  type WiringEntry,
} from "../types/componentSpecs";

const specs = specsJson as unknown as ComponentSpecsFile;

/** The wiring/pinout data also consumed by docs/CONNECTIONS.md — one JSON file, one truth. */
export function useComponentSpecs(): ComponentSpecsFile {
  return specs;
}

export function getComponentSpec(id: string): ComponentSpec | undefined {
  return specs.components.find((c) => c.id === id);
}

/** Components belonging to the given build (current-sensing or voltage-divider), plus anything shared by both. */
export function getComponentsForProfile(profile: BuildProfile): ComponentSpec[] {
  return specs.components.filter((c) => matchesProfile(c.profile, profile));
}

export function getWiringForProfile(profile: BuildProfile): WiringEntry[] {
  return specs.wiring.filter((w) => matchesProfile(w.profile, profile));
}
