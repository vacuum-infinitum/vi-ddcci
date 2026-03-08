space := $(strip) $(strip)#

wildcard-rec = $(foreach pth,$(subst **,%,$1),$(if $(findstring %,$(pth)),$(if $(filter \%%,$(pth)),$(call -wldcard-rec-$(if $(filter %/,$(pth)),dir,file),./,$(subst %,,$(pth))),$(call -wldcard-rec-$(if $(filter %/,$(pth)),dir,file),$(firstword $(subst %,$(space),$(pth))),$(word 2,$(subst %,$(space),$(pth))))),$(if $(filter %/,$(pth)),$(patsubst %.,%,$(wildcard $(pth).)),$(filter-out $(patsubst %/.,%,$(wildcard $(pth)/.)),$(wildcard $(pth))))))
-wldcard-rec-file = $(call --wldcard-rec-file,$(wildcard $(call --wldcard-rec,$(subst %,*,$(subst /%/,/,$1%$2)),$1,$(if $(filter /%,$2),$2,/*$2))))
--wldcard-rec-file = $(sort $(filter-out $(patsubst %/.,%,$(wildcard $(addsuffix /.,$1))),$1))
-wldcard-rec-dir = $(sort $(patsubst %.,%,$(wildcard $(call --wldcard-rec,$(if $(filter %/,$1)$(filter-out /,$2),$(subst %,*,$(subst /%/,/,$1%$2.))),$1,$(if $(filter /%,$2),$2.,/*$2.)))))
--wldcard-rec = $1 $(foreach dir,$(wildcard $2*/.),$(call --wldcard-rec,$(patsubst %/.,%,$(dir))$3,$(patsubst %.,%,$(dir)),$3))
