Symbols D;
Dimension D;
Vectors p0,...,p11;
#do i=1,2000
Off Statistics;
Local F = g_(1,p0,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10,p11);
TraceN,1;
Contract;
.sort
Drop F;
.sort
#enddo
.end
