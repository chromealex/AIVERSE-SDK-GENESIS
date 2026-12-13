# Secondary C3 linked replay

C3 85fac3f has now supplied the final 24 hourly transactions for
two five-layer columns with C1 heat, evaporation and precipitation,
routed freshwater, vertical and horizontal exchange. Retain the C3
synthetic initial P=(2,4) and Si=10×(1+layer index) µmol/kg from
linked.start. The initial gradient is prescribed for this replay only.
Use the C3 mass integrals without a second water calculation. Require
all final cells to reproduce C3 kg, P and Si within 1e−10 relative.
Repeat with a finite river carrying 1 and 10 µmol/kg P and Si
respectively (arbitrary, synthetic endpoint check). Debit per kg of
freshwater once. Observe the sign of the change in each surface
concentration. No section scores or tuning. Per-hour balances and
first discrepancy by cell. Preserve the C3 temperature and SP
forcing, apply no pH or salinity feedback. Prior scores stay fixed.
