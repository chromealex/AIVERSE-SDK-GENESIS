"""One surface sample for GENESIS oceanAlkalinity, schema 25. No stock mutations."""

from dataclasses import dataclass
from decimal import Decimal
from math import isfinite


@dataclass(frozen=True)
class Site:
    run: str
    region: int
    reservoir: str
    time_s: int


@dataclass(frozen=True)
class Surface:
    site: Site
    phase: str | None
    sea_dbar: float
    solution_kg: float | None
    salinity: float
    temperature_c: float
    ta_umol_kg: float
    dic_umol_kg: float


@dataclass(frozen=True)
class Dissolved:
    site: Site
    phase: str | None
    form: str
    unit: str
    amount: float | None


@dataclass(frozen=True)
class Request:
    reason: str
    payload: dict[str, float] | None = None


def _site(site):
    return (isinstance(site, Site)
            and all(type(v) is str and v.strip() for v in (site.run, site.reservoir))
            and all(type(v) is int and v >= 0 for v in (site.region, site.time_s)))


def _number(v):
    try:
        return type(v) in (float, int) and isfinite(v)
    except OverflowError:
        return False


# GPU-TWIN: exempt — input validation and unit conversion for one offline sample.
def prepare(surface: Surface, phosphate: Dissolved | None,
            silicate: Dissolved | None) -> Request:
    """Return CLI fields, or no payload when even the sample context is unsafe."""
    if not isinstance(surface, Surface) or not _site(surface.site):
        return Request("invalid_surface")
    if surface.phase != "liquid":
        return Request("unconfirmed_liquid")
    if not _number(surface.sea_dbar) or surface.sea_dbar != 0:
        return Request("unsupported_pressure")
    kg = surface.solution_kg
    if kg is None:
        return Request("unknown_mass")
    if not _number(kg) or kg < 0:
        return Request("invalid_mass")
    if kg == 0:
        return Request("no_liquid")
    base = dict(salinity=surface.salinity, temperatureC=surface.temperature_c,
                taUmolKg=surface.ta_umol_kg, dicUmolKg=surface.dic_umol_kg)
    if not all(_number(v) for v in base.values()):
        return Request("invalid_surface")
    if not (33 <= surface.salinity <= 40 and -2 <= surface.temperature_c <= 39.85
            and 0 <= surface.ta_umol_kg <= 10000 and 0 <= surface.dic_umol_kg <= 10000):
        return Request("outside_surface_range")

    terms = {}
    missing = []
    for element, record, form, key in (
            ("P", phosphate, "dissolved_inorganic_phosphate", "phosphateUmolKg"),
            ("Si", silicate, "dissolved_silicate", "silicateUmolKg")):
        if record is None:
            missing.append(element)
            continue
        if not isinstance(record, Dissolved) or not _site(record.site):
            return Request("invalid_record_" + element)
        if record.site != surface.site:
            return Request("mismatch_" + element)
        if record.phase != "liquid":
            return Request("unconfirmed_phase_" + element)
        if record.form != form or record.unit != "mol_" + element:
            return Request("wrong_basis_" + element)
        if record.amount is None:
            missing.append(element)
            continue
        if not _number(record.amount) or record.amount < 0:
            return Request("invalid_amount_" + element)
        # One mole of the element per mole of the specified dissolved pool.
        concentration = Decimal(str(record.amount)) * 1_000_000 / Decimal(str(kg))
        if concentration > 10000 or (record.amount > 0 and float(concentration) == 0):
            return Request("outside_range_" + element)
        terms[key] = float(concentration)
    if missing:
        return Request("missing_" + "_".join(missing), base)
    return Request("paired", base | terms)
